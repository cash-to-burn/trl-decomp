# Tomb Raider: Legend (PC) Decompilation Progress

## Target Binary Information
- **Target Executable**: `trl.exe` (28,102,656 bytes, PE32)
- **Debug Symbols**: `tr7.pdb` (10,202,112 bytes, Microsoft C/C++ MSF v7.00 PDB)
- **Original Source Root**: `f:\tr7\`
- **Architecture**: x86 (32-bit Windows), MSVC 2003 (VC7.1)
- **Symbol Offset Note**:
  - `mainvm.c`: Retail `.text` offset shift of `-0x4f0` relative to PDB (`0x00402150` in PDB maps to `0x00401c60` in executable).
  - `main.c` / `ArchiveFileSystem`: Retail `.text` offset shift of `-0x1790` relative to PDB (`0x0045e3a0` in PDB maps to `0x0045cc10` in executable).
  - `Save` (`MSSave`): Retail `.text` offset shift of `-0xad0` to `-0x1470` relative to PDB (`0x005bed80` in PDB maps to `0x005bd910` in executable).
  - `gameloop.cpp`: Retail `.text` offset shift of `-0x1380` relative to PDB (`0x00450950` in PDB maps to `0x0044f5d0` in executable).
  - `Stream\stream.cpp`: Retail `.text` offset shift of `-0x2ac0` relative to PDB (`0x005d6700` in PDB maps to `0x005d3c40` in executable).

---

## Startup Sequence Call Graph (`entry()` -> `WinMain()`)

```
entry() [0x00ee6ef8 / PDB 0x00ee9878] (_WinMainCRTStartup)
│
├── GetVersionExA(&osvi)
├── GetModuleHandleA(NULL)
├── GetStartupInfoA(&startupInfo)
├── GetCommandLineA() / _wincmdln()
│
└── WinMain(hInstance, hPrevInstance, lpCmdLine, nCmdShow) [0x00401c60 / PDB 0x00402150]
    │
    ├── DuplicateHandle(...) & SetThreadAffinityMask(GetCurrentThread(), 1)
    │   └── Locks main game thread to CPU Core 0 to prevent dual-core timer issues
    │
    ├── SETUP_LoadRegistrySettings() [0x00404a40]
    │   └── Reads "SOFTWARE\Crystal Dynamics\Tomb Raider: Legend" (Language, Audio, Gamepad)
    │
    ├── SETUP_LoadUserPreferences() [0x004044c0]
    │
    ├── Command-Line Parsing: "-setup" (forceOptions=1) / "-config" (forceOptions=2)
    │
    ├── MSSave::Create() [0x005bd910 / PDB 0x005bed80]
    │   ├── Allocates MSSave singleton instance (0x23578 bytes)
    │   └── MSSave::MSSave() [0x005bd7c0]
    │       ├── GetRootDir() [0x005bb7d0] -> GetShellFolderFromRegistry() / GetShellFolder()
    │       ├── Creates autosave path (%s\autosave.dat) & settings path (%s\settings.dat)
    │       └── Creates directory: "%s\Saved Games"
    │
    ├── InitFS() [0x0045c2a0 / PDB 0x0045d950] (Initializes native OS filesystem)
    │
    ├── TIMER_Init() [0x00402570 / PDB 0x00402af0] -> WIN_TimeUS() [0x00402520]
    │
    ├── InitArchive() [0x0045c300 / PDB 0x0045d9b0]
    │   └── ArchiveFileSystem::Open("BIGFILE.DAT") [0x0047a990] (Probes bigfile.000 ... bigfile.050)
    │
    ├── SetupBuildDir("PC-W") [0x0045c0e0 / PDB 0x0045d790]
    │   └── localstr_verifyexistence() [0x004e3fa0] -> if false: SetupBuildDir("PCENGLISH")
    │
    ├── localstr_set_language(g_languageID) [0x004e4010]
    ├── SETUP_LocalizeSetupDialog() [0x004057c0]
    │
    ├── CreateMutexA(NULL, FALSE, "TRLMUTEX") [0x00f10424]
    │   └── [Single-instance enforcement]:
    │       ├── EnumWindows(FindGameEnumWindowsProc, "TOMBRAIDER") [0x00401a10 / PDB 0x00401f00]
    │       └── MessageBoxUTF8() [0x00401950 / PDB 0x00401940] (If prior instance exists without window)
    │
    ├── D3D_InitManager() [0x00413880] -> PCDeviceManager::CreateInstance() [0x00ec70f0]
    │   └── Loads d3d9.dll, creates IDirect3D9, initializes PCDeviceManager singleton
    │
    ├── OS Version Verification (Requires Windows 2000 / XP, NT 5.0+)
    │
    ├── SETUP_DoSetupDialog(1, showDialog) [0x004056c0]
    │
    ├── Main Execution Cycle:
    │   ├── SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, FALSE) [Disable screensaver]
    │   ├── GAMEWINDOW_Init() [0x00403fd0]
    │   │   ├── RegisterClassA("TOMBRAIDER", RegularWndProc) [0x00403c00]
    │   │   └── CreateWindowExA(WS_EX_TOPMOST, "TOMBRAIDER", "Tomb Raider: Legend", ...)
    │   │
    │   ├── D3D_InitDevice(false) [0x004139a0] -> PCDeviceManager::CreateDevice() [0x00ec5f80]
    │   │   └── SetThreadPriority(THREAD_PRIORITY_NORMAL) & SetPriorityClass(NORMAL_PRIORITY_CLASS)
    │   │
    │   ├── MainG2(0) [0x0045cc10 / PDB 0x0045e3a0] (Core G2 Gameplay & Engine Loop)
    │   │   ├── ProcessArgs(baseAreaName, gameTracker, appData) [0x0045c530]
    │   │   │   ├── FSHelper_ReadFile("\\TR7\\game\\pc\\TR7.arg") [0x0045c450]
    │   │   │   └── Flag parsing (-NOHEALTH, -NOHINTS, -MAINMENU, -CHAPTER, -SRCONFIG, etc.)
    │   │   ├── MAIN_DoMainInit() [0x0045c940] (Loads shaders.drm, sound banks, UI)
    │   │   └── MainG2_UpdateLoop() [0x00401ab0] (Engine frame tick & state machine dispatch)
    │   │
    │   └── Shutdown & Cleanup:
    │       ├── RND_Shutdown() [0x00413a20] -> PCDeviceManager::ReleaseDevice() [0x00ec6230]
    │       ├── ReleaseFS() [0x0045c360 / PDB 0x0045da10] (Release Bigfile & FileSystem)
    │       ├── D3D_ShutdownDevice() [0x00413930] -> PCDeviceManager::DestroyInstance()
    │       ├── GAMEWINDOW_Deinit() [0x004040c0]
    │       ├── MSSave::Destroy()
    │       ├── SETUP_SaveRegistrySettings() [0x00404e00]
    │       ├── SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, oldScreensaver) [Restore screensaver]
    │       └── CloseHandle(hMutexAppIsRunning)
```

---

## Decompiled Modules & Functions

### `src/entry.cpp`
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x00ee6ef8` | `_WinMainCRTStartup` | `int entry(void)` | Decompiled & Verified |

### `src/game/pc/mainvm.cpp` & `src/game/pc/mainvm.h` (Original: `f:\tr7\game\pc\mainvm.c`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x00401c60` | `_WinMain@16` | `int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)` | Decompiled & Verified |
| `0x00401a10` | `FindGameEnumWindowsProc` | `BOOL CALLBACK FindGameEnumWindowsProc(HWND, LPARAM)` | Decompiled & Verified |
| `0x00401950` | `MessageBoxUTF8` | `void MessageBoxUTF8(HWND, const cdc::UTF8String&, const cdc::UTF8String&, UINT)` | Decompiled & Verified |
| `0x00401b50` | `TerminateGame` | `void TerminateGame(void)` | Decompiled & Verified |
| `0x00401ab0` | `MainG2_UpdateLoop` | `bool MainG2_UpdateLoop(void)` | Decompiled & Verified |

### `src/game/Save/MSSave.cpp` & `src/game/Save/MSSave.h` (Original: `_final\game\Save\`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x005bd910` | `?Create@MSSave@@SAPAV1@XZ` | `MSSave* MSSave::Create(void)` | Decompiled & Verified |
| `0x005bb5c0` | `MSSavePtr` | `MSSave* MSSavePtr(void)` | Decompiled & Verified |
| `0x005bd7c0` | `??0MSSave@@QAE@XZ` | `MSSave::MSSave(void)` | Decompiled & Verified |
| `0x005bb7d0` | `?GetRootDir@@YAPBDXZ` | `const wchar_t* MSSave::GetRootDir(wchar_t*)` | Decompiled & Verified |
| `0x005bb6b0` | `GetShellFolder` | `bool MSSave::GetShellFolder(wchar_t*)` | Decompiled & Verified |
| — | `GetShellFolderFromRegistry` | `bool MSSave::GetShellFolderFromRegistry(wchar_t*)` | Decompiled & Verified |
| — | `GetRootDirDrive` | `const wchar_t* MSSave::GetRootDirDrive(void)` | Decompiled & Verified |
| `0x005be880` | `?GetNumSaves@MSSave@@QBEIXZ` | `uint32_t MSSave::GetNumSaves(void) const` | Decompiled & Verified |
| `0x005be890` | `?GetSaveName@MSSave@@QBEPBDI@Z` | `const char* MSSave::GetSaveName(uint32_t) const` | Decompiled & Verified |
| `0x005beaf0` | `?IsAutoSaveValid@MSSave@@QBE_NXZ` | `bool MSSave::IsAutoSaveValid(void) const` | Decompiled & Verified |
| `0x005beb20` | `?IsAutoSaveCompleted@MSSave@@QBE_NXZ` | `bool MSSave::IsAutoSaveCompleted(void) const` | Decompiled & Verified |
| `0x005beb50` | `?CanLoad@MSSave@@QBE_NXZ` | `bool MSSave::CanLoad(void) const` | Decompiled & Verified |
| `0x005beb70` | `?CanSave@MSSave@@QBE_NXZ` | `bool MSSave::CanSave(void) const` | Decompiled & Verified |
| `0x005bebc0` | `?CanSaveNew@MSSave@@QBE_NXZ` | `bool MSSave::CanSaveNew(void) const` | Decompiled & Verified |
| `0x005bec10` | `?IsSavesUpdated@MSSave@@QAE_NXZ` | `bool MSSave::IsSavesUpdated(void)` | Decompiled & Verified |
| `0x005bdf10` | `?IsTransferDone@MSSave@@QAE_NXZ` | `bool MSSave::IsTransferDone(void)` | Decompiled & Verified |

### `src/game/main.cpp` & `src/game/main.h` (Original: `f:\tr7\game\main.c`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x0045c450` | `?FSHelper_ReadFile@@YAPAHPADEPAVFileSystem@cdc@@@Z` | `void* FSHelper_ReadFile(const char*, unsigned char, cdc::FileSystem*)` | Decompiled & Verified |
| `0x0045bb80` | `Arg_FindFlag` | `const char* Arg_FindFlag(const char*, const char*)` | Decompiled & Verified |
| `0x0045bc40` | `Arg_GetValue` | `void Arg_GetValue(const char*, const char*, char*)` | Decompiled & Verified |
| `0x0045bbd0` | `Arg_GetPrefix` | `void Arg_GetPrefix(const char*, char*)` | Decompiled & Verified |
| `0x0045bc00` | `Arg_GetDigits` | `void Arg_GetDigits(const char*, char*)` | Decompiled & Verified |
| `0x0045c530` | `?ProcessArgs@@YAHPADPAUGameTracker@@PAX@Z` | `int ProcessArgs(char*, void*, void*)` | Decompiled & Verified |
| `0x0045c940` | `?MAIN_DoMainInit@@YAXXZ` | `void MAIN_DoMainInit(void)` | Decompiled & Verified |
| `0x0045cc10` | `?MainG2@@YAHPAX@Z` | `int MainG2(void *appData)` | Decompiled & Verified |

### `src/cdc/runtime/cdcRender/pc/shared/PCDeviceManager.cpp` & `.h` (Original: `cdcRender\pc\shared\PCDeviceManager.cpp`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x00ec70f0` | `PCDeviceManager::Create` | `PCDeviceManager* PCDeviceManager::CreateInstance(void)` | Decompiled & Verified |
| `0x00ec6ff0` | `PCDeviceManager::PCDeviceManager` | `PCDeviceManager::PCDeviceManager(HMODULE, void*)` | Decompiled & Verified |
| `0x00ec6ea0` | `PCDeviceManager::~PCDeviceManager` | `PCDeviceManager::~PCDeviceManager(void)` | Decompiled & Verified |
| `0x00ec6350` | `PCDeviceManager::SetVideoConfig` | `bool PCDeviceManager::SetVideoConfig(HWND, const PCVideoConfig*)` | Decompiled & Verified |
| `0x00ec5f80` | `PCDeviceManager::CreateDevice` | `bool PCDeviceManager::CreateDevice(const PCVideoConfig*)` | Decompiled & Verified |
| `0x00ec6230` | `PCDeviceManager::ReleaseDevice` | `void PCDeviceManager::ReleaseDevice(uint32_t)` | Decompiled & Verified |
| `0x00ec62f0` | `PCDeviceManager::UpdateDeviceStatus`| `void PCDeviceManager::UpdateDeviceStatus(void)` | Decompiled & Verified |

### `src/game/archive/ArchiveFileSystem.cpp` & `src/game/archive/ArchiveFileSystem.h` (Original: `f:\tr7\game\archive\ArchiveFileSystem.cpp`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x0045c2a0` | `?InitFS@@YAXXZ` | `void InitFS(void)` | Decompiled & Verified |
| `0x0045c300` | `?InitArchive@@YAXXZ` | `void InitArchive(void)` | Decompiled & Verified |
| `0x0045c360` | `?ReleaseFS@@YAXXZ` | `void ReleaseFS(void)` | Decompiled & Verified |
| `0x0047a990` | `ArchiveFileSystem::Open` | `bool ArchiveFileSystem::Open(const char*)` | Decompiled & Verified |
| `0x0047ac70` | `ArchiveFileSystem::ArchiveFileSystem` | `ArchiveFileSystem::ArchiveFileSystem(FileSystem*)` | Decompiled & Verified |

### `src/game/pc/pclocals.cpp` & `src/game/pc/pclocals.h` (Original: `f:\tr7\game\pc\pclocals.cpp`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x0045c0e0` | `?SetupBuildDir@@YAXPBD@Z` | `void SetupBuildDir(const char*)` | Decompiled & Verified |
| `0x004e3fa0` | `localstr_verifyexistence` | `bool localstr_verifyexistence(void)` | Decompiled & Verified |
| `0x004e4010` | `localstr_set_language` | `void localstr_set_language(int)` | Decompiled & Verified |
| `0x004e4050` | `localstr_get` / `PCLOCALS_GetFixedIDLocal` | `const char *localstr_get(int)` | Decompiled & Verified |

### `src/game/pc/D3D/rnd_d3d.cpp` & `src/game/pc/D3D/rnd_d3d.h` (Original: `f:\tr7\game\pc\d3d\rnd_d3d.cpp`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x00413880` | `D3D_InitManager` | `bool D3D_InitManager(void)` | Decompiled & Verified |
| `0x004139a0` | `D3D_InitDevice` | `bool D3D_InitDevice(bool)` | Decompiled & Verified |
| `0x00413930` | `D3D_ShutdownDevice` | `void D3D_ShutdownDevice(void)` | Decompiled & Verified |
| `0x00413a20` | `RND_Shutdown` | `void RND_Shutdown(void)` | Decompiled & Verified |

### `src/game/pc/gamewindow.cpp` & `src/game/pc/gamewindow.h` (Original: `f:\tr7\game\pc\gamewindow.cpp`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x00403fd0` | `GAMEWINDOW_Init` | `void GAMEWINDOW_Init(void)` | Decompiled & Verified |
| `0x004040c0` | `GAMEWINDOW_Deinit` | `void GAMEWINDOW_Deinit(void)` | Decompiled & Verified |
| `0x004040e0` | `GAMEWINDOW_Poll` | `int GAMEWINDOW_Poll(void)` | Decompiled & Verified |
| `0x00403c00` | `RegularWndProc` | `LRESULT CALLBACK RegularWndProc(HWND, UINT, WPARAM, LPARAM)` | Decompiled & Verified |

### `src/game/pc/timer.cpp` & `src/game/pc/timer.h` (Original: `f:\tr7\game\pc\timer.c`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x00402570` | `TIMER_Init` | `void TIMER_Init(void)` | Decompiled & Verified |
| `0x00402520` | `WIN_TimeUS` | `uint64_t WIN_TimeUS(void)` | Decompiled & Verified |
| `0x00402590` | `TIMER_GetTimeUS` | `uint64_t TIMER_GetTimeUS(void)` | Decompiled & Verified |
| `0x00402ba0` | `TIMER_GetTimeMS` | `uint32_t TIMER_GetTimeMS(void)` | Decompiled & Verified |
| `0x00402610` | `TIMER_TimeDiff` | `uint32_t TIMER_TimeDiff(uint32_t, uint32_t)` | Decompiled & Verified |

### `src/game/pc/setup.cpp` & `src/game/pc/setup.h` (Original: `f:\tr7\game\pc\setup.cpp`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x00404a40` | `GAMEWINDOW_ReadSettings` | `int SETUP_LoadRegistrySettings(void)` | Decompiled & Verified |
| `0x004044c0` | `GAMEWINDOW_ReadUserPreferences` | `void SETUP_LoadUserPreferences(void)` | Decompiled & Verified |
| `0x00404e00` | `GAMEWINDOW_SaveSettings` | `void SETUP_SaveRegistrySettings(void)` | Decompiled & Verified |
| `0x004056c0` | `SETUP_DoSetupDialog` | `int SETUP_DoSetupDialog(int, int)` | Decompiled & Verified |
| `0x004057c0` | `SETUP_LocalizeSetupDialog` | `void SETUP_LocalizeSetupDialog(void)` | Decompiled & Verified |

### `src/game/pc/pcmouse.cpp` & `src/game/pc/pcmouse.h` (Original: `f:\tr7\game\pc\pcmouse.cpp`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x004051b0` | `?PCMOUSE_SetCursorPos@@YAXMM@Z` | `void PCMOUSE_SetCursorPos(float, float)` | Decompiled & Verified |
| `0x00405280` | `?PCMOUSE_IsMouseActive@@YA_NXZ` | `bool PCMOUSE_IsMouseActive(void)` | Decompiled & Verified |
| `0x004052a0` | `?PCMOUSE_DeActivateCursor@@YAXXZ` | `void PCMOUSE_DeActivateCursor(void)` | Decompiled & Verified |
| `0x004052b0` | `?PCMOUSE_ActivateCursor@@YAXXZ` | `void PCMOUSE_ActivateCursor(void)` | Decompiled & Verified |
| `0x004052d0` | `?PCMOUSE_GetCursorPos@@YAIPAM0@Z` | `uint32_t PCMOUSE_GetCursorPos(float*, float*)` | Decompiled & Verified |
| `0x00405300` | `?PCMOUSE_UpdateDelta@@YAXMM@Z` | `void PCMOUSE_UpdateDelta(float, float)` | Decompiled & Verified |
| `0x004053f0` | `?PCMOUSE_UpdateButtonDown@@YAXH@Z` | `void PCMOUSE_UpdateButtonDown(int)` | Decompiled & Verified |
| `0x00405400` | `?PCMOUSE_UpdateButtonUp@@YAXH@Z` | `void PCMOUSE_UpdateButtonUp(int)` | Decompiled & Verified |
| `0x00405410` | `?PCMOUSE_ScrollMouseWheel@@YAXH@Z` | `void PCMOUSE_ScrollMouseWheel(int)` | Decompiled & Verified |
| `0x00405430` | `?PCMOUSE_GetMouseWheelPos@@YAHXZ` | `int PCMOUSE_GetMouseWheelPos(void)` | Decompiled & Verified |
| `0x00405440` | `?PCMOUSE_SetMouseWheelPos@@YAXH@Z` | `void PCMOUSE_SetMouseWheelPos(int)` | Decompiled & Verified |
| `0x00405450` | `?PCMOUSE_GetButtonState@@YAHH@Z` | `int PCMOUSE_GetButtonState(int)` | Decompiled & Verified |
| `0x00405470` | `?PCMOUSE_DisplayCursor@@YA_NXZ` | `bool PCMOUSE_DisplayCursor(void)` | Decompiled & Verified |

### `src/game/pc/pcinput.cpp` & `src/game/pc/pcinput.h` (Original: `f:\tr7\game\pc\pcinput.cpp`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x00411850` | `?Create@InputDevice@@SAXXZ` | `void InputDevice::Create(void)` | Decompiled & Verified |
| `0x0040fec0` | `?Destroy@InputDevice@@SAXXZ` | `void InputDevice::Destroy(void)` | Decompiled & Verified |
| `0x0040fe30` | `?Update@InputDevice@@SAXXZ` | `void InputDevice::Update(void)` | Decompiled & Verified |
| `0x0040f800` | `?GetDevicePtr@InputDevice@@SAPAV1@H@Z` | `InputDevice* InputDevice::GetDevicePtr(int)` | Decompiled & Verified |
| `0x00411930` | `?EnableMouse@InputDevice@@SAX_N@Z` | `void InputDevice::EnableMouse(bool)` | Decompiled & Verified |
| `0x0040f750` | `?IsMouseEnabled@InputDevice@@SA_NXZ` | `bool InputDevice::IsMouseEnabled(void)` | Decompiled & Verified |
| `0x0040f760` | `?EnableMouseButtons@InputDevice@@SA_N_N@Z` | `bool InputDevice::EnableMouseButtons(bool)` | Decompiled & Verified |
| `0x00411490` | `PCKeyboardDevice::Poll` | `int PCKeyboardDevice::Poll(UpdateInfo*, int, bool)` | Decompiled & Verified |
| `0x004111d0` | `PCMouseDevice::Poll` | `int PCMouseDevice::Poll(UpdateInfo*, int, bool)` | Decompiled & Verified |
| `0x00410a30` | `PCGamepadDevice::Poll` | `int PCGamepadDevice::Poll(UpdateInfo*, int, bool)` | Decompiled & Verified |
| `0x0040fd20` | `PCCombinationInputDevice::Poll` | `int PCCombinationInputDevice::Poll(UpdateInfo*, int, bool)` | Decompiled & Verified |

### `src/game/sound/sound.cpp` & `src/game/sound/sound.h` (Original: `f:\tr7\game\sound\sound.cpp` / FMOD)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x005d4b00` | `?SOUND_Init@@YAXXZ` | `void SOUND_Init(void)` | Decompiled & Verified |
| `0x005cc070` | `?SOUND_Free@@YAXXZ` | `void SOUND_Free(void)` | Decompiled & Verified |
| `0x005d3e00` | `?SOUND_LoadBank@@YAHPBDH@Z` | `int SOUND_LoadBank(const char*, int)` | Decompiled & Verified |
| `0x00462220` | `?OBTABLE_GetObjectID@@YAHPAD@Z` | `int OBTABLE_GetObjectID(const char*)` | Decompiled & Verified |

### `src/game/Stream/stream.cpp` & `src/game/Stream/stream.h` (Original: `f:\tr7\game\Stream\stream.cpp`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x005d3c40` | `?STREAM_Init@@YAXXZ` | `void STREAM_Init(void)` | Decompiled & Verified |
| `0x005d3bc0` | `?STREAM_AbortAreaLoad@@YAXXZ` | `void STREAM_AbortAreaLoad(void)` | Decompiled & Verified |
| `0x005d4400` | `?STREAM_GetStreamUnitWithID@@YAPAUStreamUnit@@H@Z` | `StreamUnit* STREAM_GetStreamUnitWithID(int)` | Decompiled & Verified |
| `0x005d4440` | `?STREAM_GetStreamUnitWithName@@YAPAUStreamUnit@@PBD@Z` | `StreamUnit* STREAM_GetStreamUnitWithName(const char*)` | Decompiled & Verified |
| `0x005d43c0` | `?STREAM_GetLevelWithID@@YAPAULevel@@H@Z` | `Level* STREAM_GetLevelWithID(int)` | Decompiled & Verified |
| `0x005d48f0` | `?STREAM_MarkUnitNeeded@@YAXH@Z` | `void STREAM_MarkUnitNeeded(int)` | Decompiled & Verified |
| `0x005d4930` | `?STREAM_DumpUnit@@YAXPAUStreamUnit@@H@Z` | `void STREAM_DumpUnit(StreamUnit*, int)` | Decompiled & Verified |
| `0x005d4ac0` | `?STREAM_DumpAllUnitsNotNeeded@@YAXXZ` | `void STREAM_DumpAllUnitsNotNeeded(void)` | Decompiled & Verified |
| `0x005d4b00` | `?STREAM_DumpAllLevels@@YAXHH@Z` | `void STREAM_DumpAllLevels(int, int)` | Decompiled & Verified |
| `0x005d4d50` | `?STREAM_PollLoadQueue@@YAXXZ` | `int STREAM_PollLoadQueue(void)` | Decompiled & Verified |
| `0x005d5720` | `?STREAM_LoadLevel@@YAPAUStreamUnit@@PBDPAUStreamPortal@@H@Z` | `StreamUnit* STREAM_LoadLevel(const char*, void*, int)` | Decompiled & Verified |
| `0x005d5940` | `?STREAM_WaitForUnit@@YAXPAUStreamUnit@@@Z` | `void STREAM_WaitForUnit(StreamUnit*)` | Decompiled & Verified |

### `src/game/obtable.cpp` & `src/game/obtable.h` (Original: `f:\tr7\game\obtable.c`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x00461c60` | `?OBTABLE_InstanceInit@@YAXPAUInstance@@@Z` | `void OBTABLE_InstanceInit(Instance*)` | Decompiled & Verified |
| `0x00461d00` | `?OBTABLE_GetInstanceCollideFunc@@YAXPAUInstance@@@Z` | `void OBTABLE_GetInstanceCollideFunc(Instance*)` | Decompiled & Verified |
| `0x00461d30` | `?OBTABLE_GetInstanceAdditionalCollideFunc@@YAXPAUInstance@@@Z` | `void OBTABLE_GetInstanceAdditionalCollideFunc(Instance*)` | Decompiled & Verified |
| `0x00461d60` | `?OBTABLE_GetInstanceProcessFunc@@YAXPAUInstance@@@Z` | `void OBTABLE_GetInstanceProcessFunc(Instance*)` | Decompiled & Verified |
| `0x00461d90` | `?OBTABLE_GetInstanceQueryFunc@@YAXPAUInstance@@@Z` | `void OBTABLE_GetInstanceQueryFunc(Instance*)` | Decompiled & Verified |
| `0x00461dc0` | `?OBTABLE_GetInstanceMessageFunc@@YAXPAUInstance@@@Z` | `void OBTABLE_GetInstanceMessageFunc(Instance*)` | Decompiled & Verified |
| `0x00461df0` | `?OBTABLE_InitObjectWithID@@YAXPAUObject@@@Z` | `void OBTABLE_InitObjectWithID(Object*)` | Decompiled & Verified |
| `0x00461eb0` | `?OBTABLE_SetObjectAccess@@YAXPAUObject@@@Z` | `void OBTABLE_SetObjectAccess(Object*)` | Decompiled & Verified |
| `0x00461ef0` | `?OBTABLE_ClearObjectReferences@@YAXXZ` | `void OBTABLE_ClearObjectReferences(void)` | Decompiled & Verified |
| `0x00461f10` | `?OBTABLE_RemoveObjectEntry@@YAXPAUObject@@@Z` | `void OBTABLE_RemoveObjectEntry(Object*)` | Decompiled & Verified |
| `0x00461f40` | `?OBTABLE_FindObject@@YAPAUObject@@H@Z` | `Object* OBTABLE_FindObject(int)` | Decompiled & Verified |
| `0x00461f70` | `?OBTABLE_InitAnimPointers@@YAXPAUObjectTracker@@@Z` | `void OBTABLE_InitAnimPointers(ObjectTracker*)` | Decompiled & Verified |
| `0x00461f90` | `?OBTABLE_Init@@YAXXZ` | `void OBTABLE_Init(void)` | Decompiled & Verified |
| `0x00462220` | `?OBTABLE_GetObjectID@@YAHPAD@Z` | `int OBTABLE_GetObjectID(char*)` | Decompiled & Verified |

### `src/game/instance.cpp` & `src/game/instance.h` (Original: `f:\tr7\game\instance.c`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x004545b0` | `?INSTANCE_InitInstanceList@@YAXXZ` | `void INSTANCE_InitInstanceList(void)` | Decompiled & Verified |
| `0x00454670` | `?INSTANCE_NewInstance@@YAPAUInstance@@XZ` | `Instance* INSTANCE_NewInstance(void)` | Decompiled & Verified |
| `0x004546d0` | `?INSTANCE_InsertInstanceGroup@@YAXPAUInstance@@@Z` | `void INSTANCE_InsertInstanceGroup(Instance*)` | Decompiled & Verified |
| `0x004553f0` | `?INSTANCE_Find@@YAPAUInstance@@H@Z` | `Instance* INSTANCE_Find(int)` | Decompiled & Verified |
| `0x00455bb0` | `?INSTANCE_SetModel@@YAXPAUInstance@@H@Z` | `void INSTANCE_SetModel(Instance*, int)` | Decompiled & Verified |
| `0x00455db0` | `?INSTANCE_SetCurrentStreamUnitID@@YAXPAUInstance@@H@Z` | `void INSTANCE_SetCurrentStreamUnitID(Instance*, int)` | Decompiled & Verified |
| `0x00456770` | `?INSTANCE_PlainDeath@@YAXPAUInstance@@@Z` | `void INSTANCE_PlainDeath(Instance*)` | Decompiled & Verified |
| `0x004567c0` | `?INSTANCE_KillInstance@@YAXPAUInstance@@@Z` | `void INSTANCE_KillInstance(Instance*)` | Decompiled & Verified |
| `0x00457a20` | `?INSTANCE_BirthCommon@@YAXPAUInstance@@PAUObject@@HH@Z` | `void INSTANCE_BirthCommon(Instance*, Object*, int, int)` | Decompiled & Verified |
| `0x004582a0` | `?INSTANCE_IntroduceInstance@@YAPAUInstance@@PAUIntro@@F_N@Z` | `Instance* INSTANCE_IntroduceInstance(Intro*, short, bool)` | Decompiled & Verified |
| `0x00458600` | `?INSTANCE_BirthObjectNoParent@@YAPAUInstance@@IPAVVector3@cdc@@PAVEuler@3@PAUIntroData@@PAUObject@@HH@Z` | `Instance* INSTANCE_BirthObjectNoParent(unsigned int, cdc::Vector3*, cdc::Euler*, IntroData*, Object*, int, int)` | Decompiled & Verified |
| `0x00458750` | `?INSTANCE_BirthObject@@YAPAUInstance@@PAU1@PAUObject@@HH@Z` | `Instance* INSTANCE_BirthObject(Instance*, Object*, int, int)` | Decompiled & Verified |
| `0x00458840` | `?INSTANCE_IntroduceSavedInstance@@YAPAUInstance@@PAUSavedIntro@@PAUStreamUnit@@PAH@Z` | `Instance* INSTANCE_IntroduceSavedInstance(SavedIntro*, StreamUnit*, int*)` | Decompiled & Verified |

### `src/game/gameloop.cpp` & `src/game/gameloop.h` (Original: `f:\tr7\game\gameloop.cpp`)
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x0044f5d0` | `?GAMELOOP_AllocStaticMemory@@YAXXZ` | `void GAMELOOP_AllocStaticMemory(void)` | Decompiled & Verified |
| `0x0044f630` | `?GAMELOOP_InitGameTracker@@YAXXZ` | `void GAMELOOP_InitGameTracker(void)` | Decompiled & Verified |
| `0x0044f6d0` | `?GAMELOOP_SystemInit@@YAXPAUGameTracker@@@Z` | `void GAMELOOP_SystemInit(GameTracker*)` | Decompiled & Verified |
| `0x0044f710` | `?GAMELOOP_ResetGameStates@@YAXXZ` | `void GAMELOOP_ResetGameStates(void)` | Decompiled & Verified |
| `0x0044f740` | `?GAMELOOP_ClearGameTracker@@YAXXZ` | `void GAMELOOP_ClearGameTracker(void)` | Decompiled & Verified |
| `0x0044f7e0` | `?GAMELOOP_IntroduceInstances@@YAXPAUGameTracker@@@Z` | `void GAMELOOP_IntroduceInstances(GameTracker*)` | Decompiled & Verified |
| `0x0044f820` | `?GAMELOOP_LoadingDisplayProcess@@YAXPAUInstance@@PAUGameTracker@@@Z` | `void GAMELOOP_LoadingDisplayProcess(void*, GameTracker*)` | Decompiled & Verified |
| `0x0044f830` | `?GAMELOOP_InitRunning@@YAXPAD0@Z` | `void GAMELOOP_InitRunning(char*, char*)` | Decompiled & Verified |
| `0x0044fa30` | `?GAMELOOP_CloseRunning@@YAXXZ` | `void GAMELOOP_CloseRunning(void)` | Decompiled & Verified |
| `0x0044faa0` | `?GAMELOOP_DisplayRunning@@YAXPAUStreamUnit@@@Z` | `void GAMELOOP_DisplayRunning(StreamUnit*)` | Decompiled & Verified |
| `0x0044fba0` | `?GAMELOOP_InitStaticDefault@@YAXPAD0@Z` | `void GAMELOOP_InitStaticDefault(char*, char*)` | Decompiled & Verified |
| `0x0044fc50` | `?GAMELOOP_InitStaticChapter@@YAXPAD0H@Z` | `void GAMELOOP_InitStaticChapter(char*, char*, int)` | Decompiled & Verified |
| `0x0044fd40` | `?GAMELOOP_InitStaticDeath@@YAXPAD0@Z` | `void GAMELOOP_InitStaticDeath(char*, char*)` | Decompiled & Verified |
| `0x0044fd90` | `?GAMELOOP_DisplayStatic@@YAXXZ` | `void GAMELOOP_DisplayStatic(void)` | Decompiled & Verified |
| `0x0044fdc0` | `?GAMELOOP_CloseStatic@@YAXXZ` | `void GAMELOOP_CloseStatic(void)` | Decompiled & Verified |
| `0x0044fde0` | `?GAMELOOP_SetLoadingDisplay@@YAXH@Z` | `void GAMELOOP_SetLoadingDisplay(int)` | Decompiled & Verified |
| `0x0044fdf0` | `?GAMELOOP_InitStandardObjects@@YAXXZ` | `void GAMELOOP_InitStandardObjects(void)` | Decompiled & Verified |
| `0x0044fe20` | `?GAMELOOP_IntroducePlayerInstance@@YAPAUInstance@@HMMMH@Z` | `Instance* GAMELOOP_IntroducePlayerInstance(int, float, float, float, int)` | Decompiled & Verified |
| `0x0044ff60` | `?GAMELOOP_ResetAllScreenWipes@@YAXXZ` | `void GAMELOOP_ResetAllScreenWipes(void)` | Decompiled & Verified |
| `0x0044ff80` | `?GAMELOOP_IsWipeDone@@YAHH@Z` | `int GAMELOOP_IsWipeDone(int)` | Decompiled & Verified |
| `0x0044ffb0` | `?GAMELOOP_IsWipeStartingOrON@@YAHH@Z` | `int GAMELOOP_IsWipeStartingOrON(int)` | Decompiled & Verified |
| `0x00450010` | `?GAMELOOP_AreAnyScreenFadesOnOrStarting@@YAHXZ` | `int GAMELOOP_AreAnyScreenFadesOnOrStarting(void)` | Decompiled & Verified |
| `0x00450040` | `?GAMELOOP_SetScreenWipe@@YAXHHH@Z` | `void GAMELOOP_SetScreenWipe(int, int, int)` | Decompiled & Verified |
| `0x004500a0` | `?GAMELOOP_HandleScreenWipes@@YAXXZ` | `void GAMELOOP_HandleScreenWipes(void)` | Decompiled & Verified |
| `0x004506f0` | `?GAMELOOP_GetMainRenderUnit@@YAPAUStreamUnit@@XZ` | `StreamUnit* GAMELOOP_GetMainRenderUnit(void)` | Decompiled & Verified |
| `0x00450770` | `?GAMELOOP_DisplayGameElements@@YA_NPAUGameTracker@@@Z` | `bool GAMELOOP_DisplayGameElements(GameTracker*)` | Decompiled & Verified |
| `0x00450a30` | `?GAMELOOP_DisplayFrame@@YAXPAUGameTracker@@@Z` | `void GAMELOOP_DisplayFrame(GameTracker*)` | Decompiled & Verified |
| `0x00450a90` | `TimeWarpRamp` | `float TimeWarpRamp(float, float, float)` | Decompiled & Verified |
| `0x00450ad0` | `?GAMELOOP_DoTimeProcess@@YAXXZ` | `void GAMELOOP_DoTimeProcess(void)` | Decompiled & Verified |
| `0x004511c0` | `?GAMELOOP_ModeStartRunning@@YAXH@Z` | `void GAMELOOP_ModeStartRunning(int)` | Decompiled & Verified |
| `0x00451270` | `?GAMELOOP_ModeStartPause@@YAX_N@Z` | `void GAMELOOP_ModeStartPause(bool)` | Decompiled & Verified |
| `0x00451360` | `?GAMELOOP_ChangeMode@@YAXH@Z` | `void GAMELOOP_ChangeMode(int)` | Decompiled & Verified |
| `0x00451680` | `?GAMELOOP_ExitGame@@YAXH@Z` | `void GAMELOOP_ExitGame(int)` | Decompiled & Verified |
| `0x00451780` | `?GAMELOOP_RequestLevelChangeByName@@YAXPADPAUGameTracker@@H@Z` | `void GAMELOOP_RequestLevelChangeByName(char*, GameTracker*, int)` | Decompiled & Verified |
| `0x004517e0` | `?GAMELOOP_RequestLevelChange@@YAXPADHPAUGameTracker@@@Z` | `void GAMELOOP_RequestLevelChange(char*, int, GameTracker*)` | Decompiled & Verified |
| `0x00451820` | `?GAMELOOP_LoadingDisplay@@YAXXZ` | `void GAMELOOP_LoadingDisplay(void)` | Decompiled & Verified |
| `0x00451910` | `?GAMELOOP_LevelLoadAndInit@@YAHPADPAUGameTracker@@@Z` | `int GAMELOOP_LevelLoadAndInit(char*, GameTracker*)` | Decompiled & Verified |
| `0x00451f90` | `?GAMELOOP_Process@@YAXPAUGameTracker@@@Z` | `void GAMELOOP_Process(GameTracker*)` | Decompiled & Verified |
| `0x00452360` | `?GAMELOOP_MainLoop@@YAXPAUGameTracker@@@Z` | `void GAMELOOP_MainLoop(GameTracker*)` | Decompiled & Verified |

### `src/cdc/cdcSys/UTF8String.cpp` & `src/cdc/cdcSys/UTF8String.h`
- String helper type `cdc::UTF8String` (constructors, destructor, `ConvertToWCHAR`, memory management).

### `src/game/player/player.cpp` & `src/game/player/player.h` (Original: `f:\tr7\game\player\player.c`)
- Size assertions for `MessageQueue` (0x08), `State` (0x34), `CharacterState` (0x38), `HealthSystem` (0x0c), `SplashSystem` (0x14), `AlgoSystem` (0x10), `PlayerHoldInfo` (0x30), `GeneralAttributes` (0x28), `OldRazielData` (0xc68), `PlayerProp` (0xc98), `Player` (0x1000), `PlayerData` (0x1070), `PlayerSM` (0x510).
- Subsystem globals: `gPlayer` (0x0111707c), `gPlayerSM` (0x01117494), `playerData` (0x01116f90), `s_playerInstance` (0x010e52bc), `s_timeScale` (0x010e53d8).
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x0059d5b0` | `RazielInit` | `void RazielInit(Instance*, GameTracker*)` | Decompiled & Verified |
| `0x0059aa90` | `RazielProcess` | `void RazielProcess(Instance*, GameTracker*)` | Decompiled & Verified |
| `0x00565ce0` | `RazielCollide` | `void RazielCollide(Instance*, GameTracker*)` | Decompiled & Verified |
| `0x0058a3e0` | `RazielQuery` | `unsigned int RazielQuery(Instance*, unsigned int)` | Decompiled & Verified |
| `0x00595060` | `RazielPost` | `void RazielPost(Instance*, unsigned int, unsigned int)` | Decompiled & Verified |
| `0x0058b060` | `RazielAdditionalCollide` | `void RazielAdditionalCollide(Instance*, GameTracker*)` | Decompiled & Verified |
| `0x00565cd0` | `RazielClearData` | `void RazielClearData(Instance*)` | Decompiled & Verified |
| `0x00565ed0` | `RAZIEL_SetLookAround` | `void RAZIEL_SetLookAround(Instance*)` | Decompiled & Verified |
| `0x00565f40` | `RAZIEL_ResetLookAround` | `void RAZIEL_ResetLookAround(Instance*)` | Decompiled & Verified |
| `0x00565fba` | `RAZIEL_OkToLookAround` | `bool RAZIEL_OkToLookAround(Instance*)` | Decompiled & Verified |
| `0x00579140` | `RAZIEL_DebugHealthFillUp` | `void RAZIEL_DebugHealthFillUp(void)` | Decompiled & Verified |
| `0x005aa7b0` | `RAZIEL_DebugHurtRaziel` | `void RAZIEL_DebugHurtRaziel(void)` | Decompiled & Verified |
| `0x0057d930` | `RAZIEL_TurnHead` | `void RAZIEL_TurnHead(Instance*)` | Decompiled & Verified |

### `src/game/player/control.cpp` & `src/game/player/control.h` (Original: `f:\tr7\game\player\control.c`)
- Physics and external forces subsystem for player character.
- Struct `Force` (0x20).
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x005b2db0` | `SetFallMaxZSpeed` | `void SetFallMaxZSpeed(Instance*, float)` | Decompiled & Verified |
| `0x005b2dc0` | `SetFallMaxSideSpeed` | `void SetFallMaxSideSpeed(Instance*, float)` | Decompiled & Verified |
| `0x005b2dd0` | `SetImpulsePhysics` | `void SetImpulsePhysics(Instance*, Player*)` | Decompiled & Verified |
| `0x005b2e80` | `InitExternalForces` | `void InitExternalForces(Force*, int)` | Decompiled & Verified |
| `0x005b2ec0` | `SetExternalForce` | `void SetExternalForce(Force*, float, float, float, unsigned char, float)` | Decompiled & Verified |
| `0x005b2ef0` | `SetPhysics` | `void SetPhysics(Instance*, float, float, float, float)` | Decompiled & Verified |
| `0x005b5850` | `ResetExternalForces` | `void ResetExternalForces(Instance*)` | Decompiled & Verified |
| `0x005b5910` | `ResetPhysics` | `void ResetPhysics(Instance*, float)` | Decompiled & Verified |
| `0x005b5980` | `SetDropPhysics` | `void SetDropPhysics(Instance*, Player*)` | Decompiled & Verified |
| `0x005b5b60` | `ApplyExternalLocalForces` | `void ApplyExternalLocalForces(Player*, Instance*, Force*, int, cdc::Vector3*)` | Decompiled & Verified |
| `0x005b5d00` | `ProcessPhysics` | `void ProcessPhysics(Player*, CharacterState*, int, int)` | Decompiled & Verified |

### `src/game/playercntrl.cpp` & `src/game/playercntrl.h` (Original: `f:\tr7\game\playercntrl.c`)
- Global player control toggle (`gPlayerControl_Enabled` at `0x00f159f4`).
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x00463b40` | `?PLAYERCNTRL_Enable@@YAXXZ` | `void PLAYERCNTRL_Enable(void)` | Decompiled & Verified |
| `0x00463b50` | `?PLAYERCNTRL_Disable@@YAXXZ` | `void PLAYERCNTRL_Disable(void)` | Decompiled & Verified |

### `src/game/camera/camera.cpp` & `src/game/camera/camera.h` (Original: `f:\tr7\game\camera\camera.c`)
- Size assertions for `CameraCore` (0x300), `CameraKey` (0x18), `FollowTransitionData` (0x24), `FollowSplinecamData` (0x50), `SplinecamData` (0x50), `SplinecamParams` (0x7c), `SavedCinematic` (0x230), `NextCamData` (0x140), `CameraDataUnion` (0x160), and `Camera` (0x1320).
- Subsystem globals: `theCamera` (0x010fc5a0 / PDB 0x010fd7a0), `g_cameraAxisFlags` (0x01075ac8), `camera_shakeOffset` (0x010fc360).
- Input axis scale routines: `INPUT_SetAxisScale` (0x00452570), `INPUT_GetAxisScale` (0x004525b0).
| Address (VA) | PDB Symbol | Signature | Status |
|---|---|---|---|
| `0x0047c030` | `CAMERA_Initialize` | `void CAMERA_Initialize(Camera*)` | Decompiled & Verified |
| `0x0047c570` | `CAMERA_Lock` | `void CAMERA_Lock(Camera*, int)` | Decompiled & Verified |
| `0x0047c590` | `CAMERA_Unlock` | `void CAMERA_Unlock(Camera*, int)` | Decompiled & Verified |
| `0x0047c5b0` | `CAMERA_SetSmoothValue` | `void CAMERA_SetSmoothValue(Camera*, int)` | Decompiled & Verified |
| `0x0047c610` | `CAMERA_Adjust_tilt_stay_in_place` | `void CAMERA_Adjust_tilt_stay_in_place(Camera*, int)` | Decompiled & Verified |
| `0x0047c6a0` | `CAMERA_Adjust_tilt` | `void CAMERA_Adjust_tilt(Camera*, int)` | Decompiled & Verified |
| `0x0047c720` | `CAMERA_Adjust_distance` | `void CAMERA_Adjust_distance(Camera*, int)` | Decompiled & Verified |
| `0x0047c770` | `CAMERA_Adjust_ZOffset` | `void CAMERA_Adjust_ZOffset(Camera*, int)` | Decompiled & Verified |
| `0x0047c780` | `CAMERA_Adjust_rotation` | `void CAMERA_Adjust_rotation(Camera*, int)` | Decompiled & Verified |
| `0x0047c820` | `CAMERA_Adjust_roll` | `void CAMERA_Adjust_roll(int, int)` | Decompiled & Verified |
| `0x0047c990` | `CAMERA_ChangeToUnderWater` | `void CAMERA_ChangeToUnderWater(Camera*, Instance*)` | Decompiled & Verified |
| `0x0047cab0` | `CAMERA_ChangeOutOfWade` | `void CAMERA_ChangeOutOfWade(Camera*, Instance*)` | Decompiled & Verified |
| `0x0047acc0` | `CAMERA_SaveMode` | `void CAMERA_SaveMode(Camera*, int)` | Decompiled & Verified |
| `0x0047b240` | `CAMERA_SetMode` | `void CAMERA_SetMode(Camera*, int)` | Decompiled & Verified |
| `0x0047d760` | `CAMERA_SetVertigo` | `void CAMERA_SetVertigo(int, int, int)` | Decompiled & Verified |
| `0x0047d860` | `CAMERA_SetValueByEvent` | `void CAMERA_SetValueByEvent(Camera*, int, int)` | Decompiled & Verified |
| `0x0047dc00` | `CAMERA_SetAxisInversionX` | `void CAMERA_SetAxisInversionX(bool)` | Decompiled & Verified |
| `0x0047dc30` | `CAMERA_SetAxisInversionY` | `void CAMERA_SetAxisInversionY(bool)` | Decompiled & Verified |
| `0x0047dc80` | `CAMERA_GetAxisInversionX` | `bool CAMERA_GetAxisInversionX(void)` | Decompiled & Verified |
| `0x0047dca0` | `CAMERA_GetAxisInversionY` | `bool CAMERA_GetAxisInversionY(void)` | Decompiled & Verified |
| `0x0047dcc0` | `CAMERA_SetAimAxisInversionX` | `void CAMERA_SetAimAxisInversionX(bool)` | Decompiled & Verified |
| `0x0047dcf0` | `CAMERA_SetAimAxisInversionY` | `void CAMERA_SetAimAxisInversionY(bool)` | Decompiled & Verified |
| `0x0047dd20` | `CAMERA_GetAimAxisInversionX` | `bool CAMERA_GetAimAxisInversionX(void)` | Decompiled & Verified |
| `0x0047dd40` | `CAMERA_GetAimAxisInversionY` | `bool CAMERA_GetAimAxisInversionY(void)` | Decompiled & Verified |
| `0x0047dd60` | `CAMERA_Restore` | `void CAMERA_Restore(Camera*, int)` | Decompiled & Verified |
| `0x0047de30` | `CAMERA_QueryMode` | `int CAMERA_QueryMode(Camera*)` | Decompiled & Verified |
| `0x0047e0e0` | `CAMERA_SetShakeNoPadshock` | `void CAMERA_SetShakeNoPadshock(Camera*, int, int)` | Decompiled & Verified |
| `0x0047e180` | `CAMERA_SetShake` | `void CAMERA_SetShake(Camera*, int, int)` | Decompiled & Verified |
| `0x0047e1e0` | `CAMERA_Relocate` | `void CAMERA_Relocate(Camera*, cdc::Vector3*, int)` | Decompiled & Verified |
| `0x0047e860` | `CAMERA_SetShakeRamp` | `void CAMERA_SetShakeRamp(int, int, int, int)` | Decompiled & Verified |
| `0x0047ff50` | `CAMERA_RestoreMode` | `void CAMERA_RestoreMode(Camera*)` | Decompiled & Verified |
| `0x004803e0` | `CAMERA_ChangeToOutOfWater` | `void CAMERA_ChangeToOutOfWater(Camera*, Instance*)` | Decompiled & Verified |

### Camera Support Subsystem (`src/game/camera/camerasupport.cpp`, `src/game/camera/camerasupport.h`)
Original Module: `f:\tr7\game\camera\cameraSupport.c` (PDB -> Retail shift: `-0x1b10`)

| Address (Retail) | Function / Symbol | Signature / Purpose | Status |
| :--- | :--- | :--- | :--- |
| `0x0048c6d0` | `CriticalDampValue` | `void CriticalDampValue(int, float*, float, float*, float*, float)` | Decompiled & Verified |
| `0x0048c840` | `CriticalDampValueControl` | `void CriticalDampValueControl(float*, float, float*, float*, float, float)` | Decompiled & Verified |
| `0x0048c8d0` | `CAMERA_CalcRotation` | `void CAMERA_CalcRotation(cdc::Euler*, const cdc::Vector3*, const cdc::Vector3*)` | Decompiled & Verified |
| `0x0048ca00` | `CAMERA_CircleAnglef` | `float CAMERA_CircleAnglef(float)` | Decompiled & Verified |
| `0x0048ca60` | `CAMERA_SetZRotation` | `void CAMERA_SetZRotation(Camera*, float)` | Decompiled & Verified |
| `0x0048ca90` | `CAMERA_SignedAngleDifference` | `float CAMERA_SignedAngleDifference(float, float)` | Decompiled & Verified |
| `0x0048caf0` | `CAMERA_FocusInstanceMoved` | `bool CAMERA_FocusInstanceMoved(Camera*)` | Decompiled & Verified |
| `0x0048cb80` | `CAMERA_AngleMoveTowardf` | `void CAMERA_AngleMoveTowardf(float*, float, float)` | Decompiled & Verified |
| `0x0048cc50` | `AngleMoveToward` | `void AngleMoveToward(float*, float, float)` | Decompiled & Verified |
| `0x0048cc70` | `Decouple_AngleMoveToward` | `void Decouple_AngleMoveToward(float*, float, float)` | Decompiled & Verified |
| `0x0048ccc0` | `CriticalDampPosition` | `void CriticalDampPosition(int, cdc::Vector3*, const cdc::Vector3*, cdc::Vector3*, cdc::Vector3*, float)` | Decompiled & Verified |
| `0x0048d100` | `CriticalDampPositionControl` | `void CriticalDampPositionControl(cdc::Vector3*, const cdc::Vector3*, cdc::Vector3*, cdc::Vector3*, float, float)` | Decompiled & Verified |
| `0x0048d200` | `CriticalDampAngle` | `void CriticalDampAngle(int, float*, float, float*, float*, float)` | Decompiled & Verified |
| `0x0048d2a0` | `CriticalDampAngleControl` | `void CriticalDampAngleControl(float*, float, float*, float*, float, float)` | Decompiled & Verified |
| `0x0048d340` | `CAMERA_CalcZRotation` | `float CAMERA_CalcZRotation(const cdc::Vector3*, const cdc::Vector3*)` | Decompiled & Verified |
| `0x0048d380` | `CAMERA_AngleDifference` | `float CAMERA_AngleDifference(float, float)` | Decompiled & Verified |
| `0x0048d410` | `CAMERA_LimitRotation` | `float CAMERA_LimitRotation(Camera*, float)` | Decompiled & Verified |
| `0x0048d580` | `CAMERA_CalcPosition` | `void CAMERA_CalcPosition(cdc::Vector3*, const cdc::Vector3*, const cdc::Euler*, float)` | Decompiled & Verified |

### Camera View Volume Subsystem (`src/game/camera/cameravv.cpp`, `src/game/camera/cameravv.h`)
Original Module: `f:\tr7\game\camera\cameraVV.c` (PDB -> Retail shift: `-0x1b10`)

| Address (Retail) | Function / Symbol | Signature / Purpose | Status |
| :--- | :--- | :--- | :--- |
| `0x0048d650` | `CAMERA_CalculateViewVolumeNormals` | `void CAMERA_CalculateViewVolumeNormals(CameraCore*)` | Decompiled & Verified |
| `0x0048d970` | `CAMERA_AspectAdjustMatrixf` | `void CAMERA_AspectAdjustMatrixf(cdc::Matrix*)` | Decompiled & Verified |
| `0x0048da40` | `CAMERA_SetNewProjDistance` | `void CAMERA_SetNewProjDistance(CameraCore*, float, float)` | Decompiled & Verified |
| `0x0048da60` | `CAMERA_SphereIntersectsViewVolume` | `int CAMERA_SphereIntersectsViewVolume(cdc::Vector3*, CameraCore*)` | Decompiled & Verified |
| `0x0048db70` | `CAMERA_CalcVVClipInfo` | `void CAMERA_CalcVVClipInfo(CameraCore*)` | Decompiled & Verified |
| `0x0048ddd0` | `CAMERA_CalculateWCTransform` | `void CAMERA_CalculateWCTransform(CameraCore*)` | Decompiled & Verified |
| `0x0048e100` | `CAMERA_SetViewVolume` | `void CAMERA_SetViewVolume(CameraCore*)` | Decompiled & Verified |
| `0x0048e120` | `CAMERA_SetDefaultViewVolume` | `void CAMERA_SetDefaultViewVolume(CameraCore*)` | Decompiled & Verified |
| `0x0048e150` | `CAMERA_SetProjDistance2` | `void CAMERA_SetProjDistance2(CameraCore*, float)` | Decompiled & Verified |
| `0x0048e210` | `CAMERA_SetProjDistance` | `void CAMERA_SetProjDistance(CameraCore*, float)` | Decompiled & Verified |

### Camera Focus Subsystem (`src/game/camera/camerafocus.cpp`, `src/game/camera/camerafocus.h`, `src/game/globalinfo.h`)
Original Module: `f:\tr7\game\camera\cameraFocus.c` (PDB -> Retail shift: `-0x1a30` to `-0x1a40`)

| Address (Retail) | Function / Symbol | Signature / Purpose | Status |
| :--- | :--- | :--- | :--- |
| `0x00485c50` | `CAMERA_CreateNewFocuspoint` | `void CAMERA_CreateNewFocuspoint(Camera*)` | Decompiled & Verified |
| `0x00485cc0` | `CAMERA_SetMaxVel` | `void CAMERA_SetMaxVel(Camera*)` | Decompiled & Verified |
| `0x00485cd0` | `CAMERA_FocusHeight` | `float CAMERA_FocusHeight(Camera*)` | Decompiled & Verified |
| `0x00485d50` | `CAMERA_SetInstanceFocus` | `void CAMERA_SetInstanceFocus(Camera*, Instance*)` | Decompiled & Verified |
| `0x00485df0` | `CAMERA_GetInterestInstFocus` | `static cdc::Vector3 CAMERA_GetInterestInstFocus(Camera*)` | Decompiled & Verified |
| `0x00486030` | `CAMERA_CalcFocusOffset` | `static cdc::Vector3 CAMERA_CalcFocusOffset(Camera*)` | Decompiled & Verified |
| `0x004860e0` | `CAMERA_SetFocus` | `void CAMERA_SetFocus(Camera*, cdc::Vector3*)` | Decompiled & Verified |
| `0x010c0998` | `globalInfo` | `GlobalInfo*` (`CameraDefaults` + global info layout) | Documented |

### Camera Behind Subsystem (`src/game/camera/camerabehind.cpp`, `src/game/camera/camerabehind.h`, `src/game/player/player.h`)
Original Module: `f:\tr7\game\camera\cameraBehind.c` (PDB -> Retail shift: `-0x19a0`)

| Address (Retail) | Function / Symbol | Signature / Purpose | Status |
| :--- | :--- | :--- | :--- |
| `0x00480470` | `CAMERA_CalcAutoCenterData` | `void CAMERA_CalcAutoCenterData(Camera*, float*, float*)` | Decompiled & Verified |
| `0x00480610` | `CAMERA_CalcFollowPosition` | `static void CAMERA_CalcFollowPosition(Camera*, cdc::Euler*)` | Decompiled & Verified |
| `0x00480a40` | `CAMERA_UpdateFocusDistance` | `static void CAMERA_UpdateFocusDistance(Camera*)` | Decompiled & Verified |
| `0x00480b80` | `CAMERA_UpdateFocusTilt` | `static void CAMERA_UpdateFocusTilt(Camera*)` | Decompiled & Verified |
| `0x00480c70` | `CAMERA_UpdateFocusRotate` | `static void CAMERA_UpdateFocusRotate(Camera*)` | Decompiled & Verified |
| `0x00480dc0` | `CameraGetShapeValue` | `float CameraGetShapeValue(shapeValueParams*)` | Decompiled & Verified |
| `0x00480e90` | `CAMERA_ResetFollowTransition` | `void CAMERA_ResetFollowTransition(Camera*)` | Decompiled & Verified |
| `0x00480ef0` | `CAMERA_CalcFocusOffsetForSwim` | `static cdc::Vector3 CAMERA_CalcFocusOffsetForSwim(Camera*)` | Decompiled & Verified |
| `0x00480f50` | `CAMERA_FollowPlayerSwimTilt` | `static void CAMERA_FollowPlayerSwimTilt(Camera*)` | Decompiled & Verified |
| `0x00481100` | `CAMERA_DesiredCombatCamAngle` | `static float CAMERA_DesiredCombatCamAngle(Camera*, const cdc::Vector3*)` | Decompiled & Verified |
| `0x00481180` | `CAMERA_FollowGoBehindPlayer` | `static void CAMERA_FollowGoBehindPlayer(Camera*, float)` | Decompiled & Verified |
| `0x00481550` | `CAMERA_OffsetRecentZPos` | `void CAMERA_OffsetRecentZPos(const cdc::Vector3&)` | Decompiled & Verified |
| `0x00481580` | `CAMERA_UpdateFocusRotationX` | `static void CAMERA_UpdateFocusRotationX(Camera*, Instance*)` | Decompiled & Verified |
| `0x004824b0` | `CAMERA_GenericCameraProcess` | `void CAMERA_GenericCameraProcess(Camera*)` | Decompiled & Verified |
| `EngagedInstance` | `struct EngagedInstance` | Player sensory engaged-instance list entry (`0x60` bytes) | Documented |

### Camera Look Subsystem (`src/game/camera/cameralook.cpp`, `src/game/camera/cameralook.h`, `src/game/player/player.h`)
Original Module: `f:\tr7\game\camera\cameraLook.c` (PDB -> Retail shift: `-0x1a40`)

| Address (Retail) | Function / Symbol | Signature / Purpose | Status |
| :--- | :--- | :--- | :--- |
| `0x00486450` | `CAMERA_SetStickyLookMode` | `void CAMERA_SetStickyLookMode(Camera*)` | Decompiled & Verified |
| `0x00486460` | `CAMERA_SetAccurateAimMode` | `void CAMERA_SetAccurateAimMode(Camera*)` | Decompiled & Verified |
| `0x00486470` | `CAMERA_SetLookFocusAndBase` | `void CAMERA_SetLookFocusAndBase(Camera*)` | Decompiled & Verified |
| `0x00486510` | `CAMERA_EndLook` | `void CAMERA_EndLook(Camera*)` | Decompiled & Verified |
| `0x00486730` | `CAMERA_BezierLine` | `static float CAMERA_BezierLine(float, float, float)` | Decompiled & Verified |
| `0x00486780` | `CAMERA_AccurateAimInterpTime` | `float CAMERA_AccurateAimInterpTime(Camera*)` | Decompiled & Verified |
| `0x004867a0` | `CAMERA_InitAimAssist` | `void CAMERA_InitAimAssist()` | Decompiled & Verified |
| `0x00486820` | `CAMERA_AimAssist` | `void CAMERA_AimAssist(Camera*, cdc::Vector3*)` | Decompiled & Verified |
| `0x00486c90` | `CAMERA_ResetStickyLookMode` | `void CAMERA_ResetStickyLookMode(Camera*)` | Decompiled & Verified |
| `0x00486cb0` | `CAMERA_ResetAccurateAimMode` | `void CAMERA_ResetAccurateAimMode(Camera*)` | Decompiled & Verified |
| `0x00486cd0` | `CAMERA_StartLookaroundMode` | `void CAMERA_StartLookaroundMode(Camera*)` | Decompiled & Verified |
| `0x00486df0` | `CAMERA_StartAccurateAimMode` | `void CAMERA_StartAccurateAimMode(Camera*)` | Decompiled & Verified |
| `0x00486fb0` | `CAMERA_ForceEndLookaroundMode` | `void CAMERA_ForceEndLookaroundMode(Camera*)` | Decompiled & Verified |
| `0x00486fd0` | `CAMERA_LookProcess` | `void CAMERA_LookProcess(Camera*)` | Decompiled & Verified |
| `0x00487540` | `CAMERA_AccurateAimProcessInputs` | `void CAMERA_AccurateAimProcessInputs(Camera*, float*, float*)` | Decompiled & Verified |
| `0x004877d0` | `CAMERA_AccurateAimProcess` | `void CAMERA_AccurateAimProcess(Camera*)` | Decompiled & Verified |
| `0x00487c30` | `CAMERA_TurretProcess` | `void CAMERA_TurretProcess(Camera*)` | Decompiled & Verified |
| `0x010fc57c` | `cameraTurretInterp` | `float cameraTurretInterp` | Documented |
| `TurretProp` / `TurretData` / `TurretState` | Turret camera data structs (`0x144` / `0x160` / `0x54` bytes) | Documented |
| `StateObj` / `StateMachine` | Player state machine layout (`0x14` / `0x4c` bytes) | Documented |

---

### Camera Spline Subsystem (`src/game/camera/cameraspline.h`, `src/game/camera/cameraspline.cpp`, `src/game/spline.h`)
Original Module: `f:\tr7\game\camera\cameraSpline.c` (`0x00488130`–`0x0048a17c` retail)
- Also updated `cdc::Quat` / `cdc::Dist2` (`0x004880e0`) in [src/cdc/runtime/cdcMath/Math.h](src/cdc/runtime/cdcMath/Math.h), `Level` (`0x130` bytes) in [src/game/Stream/stream.h](src/game/Stream/stream.h), `INSTANCE_FindIntroUniqueID` (`0x00455370`) in [src/game/instance.h](src/game/instance.h), and `CriticalDampPositionControl` 7-arg `transition` param in [src/game/camera/camerasupport.h](src/game/camera/camerasupport.h) / [src/game/camera/camerasupport.cpp](src/game/camera/camerasupport.cpp).

| Address | Symbol | Signature / Type | Status |
| :--- | :--- | :--- | :--- |
| `0x004880e0` | `cdc::Dist2` | `float Dist2(const Vector&, const Vector&)` | Decompiled & Verified |
| `0x00488130` | `CAMERA_ClearSplineKeyValues` | `void CAMERA_ClearSplineKeyValues(MultiSpline*)` | Decompiled & Verified |
| `0x00488140` | `CAMERA_ResetSplineCombatSettings` | `void CAMERA_ResetSplineCombatSettings(Camera*)` | Decompiled & Verified |
| `0x00488190` | `CAMERA_Lock_Control_Angle` | `void CAMERA_Lock_Control_Angle(Camera*)` | Decompiled & Verified |
| `0x004882a0` | `CAMERA_Unlock_Control_Angle` | `void CAMERA_Unlock_Control_Angle(Camera*)` | Decompiled & Verified |
| `0x004882b0` | `CAMERA_SetSpline0` | `void CAMERA_SetSpline0(Camera*, Intro*, int, int)` | Decompiled & Verified |
| `0x00488350` | `CAMERA_SetSpline1` | `void CAMERA_SetSpline1(Camera*, Intro*, int, int)` | Decompiled & Verified |
| `0x004883f0` | `CAMERA_SetSpline2` | `void CAMERA_SetSpline2(Camera*, Intro*, int, int)` | Decompiled & Verified |
| `0x00488490` | `CAMERA_SetSplineWidths` | `void CAMERA_SetSplineWidths(int, int, int, int)` | Decompiled & Verified |
| `0x004884c0` | `CAMERA_SourceNumber` | `int CAMERA_SourceNumber(Camera*)` | Decompiled & Verified |
| `0x00488500` | `CAMERA_ProcessSplineCamLevelData` | `int CAMERA_ProcessSplineCamLevelData(Camera*, SplineCameraLevelData*)` | Decompiled & Verified |
| `0x00488b50` | `CAMERA_SetSplineCameraFromLevelData` | `void CAMERA_SetSplineCameraFromLevelData(Camera*, Level*, int)` | Decompiled & Verified |
| `0x00488b70` | `CAMERA_NearestPointOnLine` | `float CAMERA_NearestPointOnLine(cdc::Vector3*, cdc::Vector3*, cdc::Vector3*, cdc::Vector3*)` | Decompiled & Verified |
| `0x00488c60` | `CAMERA_DoWideSplineCalc` | `void CAMERA_DoWideSplineCalc(Camera*, cdc::Vector3*, Spline*, int, float, cdc::Vector3*, float, float)` | Decompiled & Verified |
| `0x00488f70` | `CAMERA_DoWideSplineCalcZ` | `void CAMERA_DoWideSplineCalcZ(Camera*, cdc::Vector3*, Spline*, cdc::Vector3*, float, float)` | Decompiled & Verified |
| `0x004890e0` | `CAMERA_SplineGetNearestPointTarget` | `float CAMERA_SplineGetNearestPointTarget(Camera*, Spline*, cdc::Vector3*, int*, cdc::Vector3*, float*)` | Decompiled & Verified |
| `0x004893c0` | `CAMERA_CalcSplinecamPos` | `static void CAMERA_CalcSplinecamPos(Camera*, SplinecamData*, cdc::Vector3*, cdc::Vector3*)` | Decompiled & Verified |
| `0x004895a0` | `CAMERA_SplineProcess` | `void CAMERA_SplineProcess(Camera*)` | Decompiled & Verified |
| `0x00489ff0` | `CAMERA_CalcFollowSplinecamPos` | `void CAMERA_CalcFollowSplinecamPos(Camera*, cdc::Vector3*, cdc::Vector3*)` | Decompiled & Verified |
| `SplineKey` / `RSplineKey` / `SplineState` / `Spline` / `RSpline` / `MultiSpline` | Spline data structs (`0x40` / `0x20` / `0x08` / `0x50` / `0x30` / `0x70` bytes) | Documented |
| `SplineCameraLevelData` / `Level` | Level spline camera data & Level structs (`0x58` / `0x130` bytes) | Documented |

### Camera Cinematic & Support (`f:\tr7\game\camera\cameracinematic.cpp`, `src/game/camera/camerasupport.cpp`)

| Address | Symbol | Signature / Type | Status |
| :--- | :--- | :--- | :--- |
| `0x00483420` | `CAMERA_CinematicDone` | `int CAMERA_CinematicDone(Camera*)` | Decompiled & Verified |
| `0x00483440` | `CAMERA_CinematicProcess` | `void CAMERA_CinematicProcess(Camera*)` | Decompiled & Verified |
| `0x0048c980` | `CAMERA_SetTarget` | `void CAMERA_SetTarget(Camera*, const cdc::Vector3*)` | Decompiled & Verified |
| `0x010fd960` | `Cinematic_lastPosition` | `cdc::Vector3` (last cinematic camera position) | Documented |

---

## Build Verification
- Cross-compiler target: `i686-w64-mingw32-g++` (32-bit Windows PE)
- CMake library target: `libtrl_decomp_core.a` (clean compile and link)

---

### Camera Stack (`src/game/camera/camerastack.h`, `src/game/camera/camerastack.cpp`, `src/game/player/markup.h`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `CameraStackCircleAnglef` | `0x0048a180` / `0x0048bc40` | [x] Done | `camerastack.cpp` |
| `CameraStackCombineData` | `0x0048a1e0` / `0x0048bca0` | [x] Done | `camerastack.cpp` |
| `CameraStackUpdateCameraSystem` | `0x0048b240` / `0x0048cd00` | [x] Done | `camerastack.cpp` |
| `CameraStackRefreshCameraSystem` | `0x0048bc40` / `0x0048d700` | [x] Done | `camerastack.cpp` |
| `CameraStackRefreshCameraSystemResetTilt` | `0x0048bc50` / `0x0048d710` | [x] Done | `camerastack.cpp` |
| `CameraStackInit` | `0x0048bc60` / `0x0048d720` | [x] Done | `camerastack.cpp` |
| `CameraStackInitDTPID` | `0x0048bd10` / `0x0048d7d0` | [x] Done | `camerastack.cpp` |
| `CameraStackClearMarkupCam` | `0x0048bd40` / `0x0048d800` | [x] Done | `camerastack.cpp` |
| `CameraStackCombineAll` | `0x0048bd70` / `0x0048d830` | [x] Done | `camerastack.cpp` |
| `CameraStackClear` | `0x0048be70` / `0x0048d930` | [x] Done | `camerastack.cpp` |
| `CameraStackSetBase` | `0x0048bed0` / `0x0048d990` | [x] Done | `camerastack.cpp` |
| `CameraStackSetBaseDTPID` | `0x0048bf20` / `0x0048d9e0` | [x] Done | `camerastack.cpp` |
| `CameraStackSetBaseDTPIDRecheck` | `0x0048bf70` / `0x0048da30` | [x] Done | `camerastack.cpp` |
| `CameraStackAddCamera` | `0x0048bf90` / `0x0048da50` | [x] Done | `camerastack.cpp` |
| `CameraStackRemoveCamera` | `0x0048c020` / `0x0048db10` | [x] Done | `camerastack.cpp` |
| `CameraStackAddCameraDTPID` | `0x0048c0c0` / `0x0048dbd0` | [x] Done | `camerastack.cpp` |
| `CameraStackRemoveCameraDTPID` | `0x0048c0f0` / `0x0048dc00` | [x] Done | `camerastack.cpp` |
| `CameraStackProcessPlayerState` | `0x0048c110` / `0x0048dc20` | [x] Done | `camerastack.cpp` |
| `CameraStackMain` | `0x0048c6a0` / `0x0048e1b0` | [x] Done | `camerastack.cpp` |
- **Globals & Structs Added**: `theCameraStack` (`0x010fda98`), `safeGrabTimer` (`0x010fdd28`); `CameraDTPData` (`0x74`), `CameraStackInfo` (`0x08`), `movementCameraOverrides` (`0x10`), `CameraStack` (`0x290`) in `src/game/camera/camerastack.h`; `MarkUp` (`0x30`), `MarkUpBox` (`0x40`), `MarkupDTPCam` (`0x0c`), `PlayerMarkupCamInfo` (`0x10`) in `src/game/player/markup.h`; `GenericIntroData` (`0x18`), `IntroData` (`0x04`) in `src/game/instance.h`; markup/state fields and helper declarations in `src/game/player/player.h`.

---

### Camera Collide (`src/game/camera/cameracollide.h`, `src/game/camera/cameracollide.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `CAMERA_update_dist_debounced` | `0x00483c50` / `0x00485680` | [x] Done | `cameracollide.cpp` |
| `CAMERA_CalcIntersectAngle` | `0x00483c80` / `0x004856b0` | [x] Done | `cameracollide.cpp` |
| `CAMERA_SetupColInfo` | `0x00483d40` / `0x00485770` | [x] Done | `cameracollide.cpp` |
| `CAMERA_dampgetline` | `0x00483ec0` / `0x004858f0` | [x] Done | `cameracollide.cpp` |
| `CAMERA_GetLineAngle` | `0x00483f90` / `0x004859c0` | [x] Done | `cameracollide.cpp` |
| `CAMERA_ACNoForcedMovement` | `0x00484200` / `0x00485c30` | [x] Done | `cameracollide.cpp` |
| `CAMERA_AbsoluteCollision` | `0x00484830` / `0x00486260` | [x] Done | `cameracollide.cpp` |
| `CAMERA_SphereToSphereWithLines` | `0x00484910` / `0x00486340` | [x] Done | `cameracollide.cpp` |
| `CAMERA_DoPanicCheck` | `0x00485570` / `0x00486fa0` | [x] Done | `cameracollide.cpp` |
| `CAMERA_Panic` | `0x00485600` / `0x00487030` | [x] Done | `cameracollide.cpp` |
| `CAMERA_DoCameraCollision` | `0x004857b0` / `0x004871e0` | [x] Done | `cameracollide.cpp` |
- **Globals & Structs Added**: `previousCollision` (`0x010fd970`), `CameraLine_startPt[5]` (`0x010fd980`), `CameraLine_endPt[5]` (`0x010fd9d0`); `IndexedFace` (`0x0a`), `MTriangle` (`0x30`), `Mesh` (`0x50`), `TerrainGroup` (`0xb0`), `PCollideInfo` (`0x60`), `CameraCollisionInfo` (`0x90`) in `src/game/camera/cameracollide.h`; replaced manual `CAMERA_DoCameraCollision` externs in `cameralook.cpp` and `camerabehind.cpp` with `#include "game/camera/cameracollide.h"`.

---

### Animation Tracker (`src/game/anim/anitracker.h`, `src/game/anim/anitracker.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `ANITRACKER_AllocateAnimation` (`static`) | `0x00477a50` / `0x00479390` | [x] Done | `anitracker.cpp` |
| `ANITRACKER_FreeAnimation` | `0x00477ab0` / `0x004793f0` | [x] Done | `anitracker.cpp` |
| `ANITRACKER_FindAnimation` | `0x00477af0` / `0x00479430` | [x] Done | `anitracker.cpp` |
| `ANITRACKER_TranslateAnimationList` | `0x00477b30` / `0x00479470` | [x] Done | `anitracker.cpp` |
| `ANITRACKER_Init` | `0x00477b80` / `0x004794c0` | [x] Done | `anitracker.cpp` |
| `ANITRACKER_ResolveAnimation` | `0x00477ba0` / `0x004794e0` | [x] Done | `anitracker.cpp` |
- **Globals & Structs Added**: `gFirstEmptyAnimation` (`0x010fa350`), `gNumLoadedAnimations` (`0x010fa354`), `aniTracker[1024]` (`0x010fa358`); `AnimListEntry` (`0x04`), `_AniTracker` (`0x08`) in `src/game/anim/anitracker.h`.

---

### Math3D (`src/game/math3d.h`, `src/game/math3d.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `cdc::Vector::Len4` | `0x0045f5f0` / `0x00460da0` | [x] Done | `cdcMath/Math.h` |
| `MATH3D_QuatLogToMatrix` | `0x0045f690` / `0x00460e40` | [x] Done | `math3d.cpp` |
| `MATH3D_AngleFromVector` | `0x0045f800` / `0x00460fb0` | [x] Done | `math3d.cpp` |
| `MATH3D_AngleFromPosToPosf` | `0x0045f840` / `0x00460ff0` | [x] Done | `math3d.cpp` |
| `MATH3D_ElevationFromPosToPosf` | `0x0045f880` / `0x00461030` | [x] Done | `math3d.cpp` |
| `MATH3D_ElevationFromVector` | `0x0045f900` / `0x004610b0` | [x] Done | `math3d.cpp` |
| `MATH3D_RotationFromPosToPosf` | `0x0045f970` / `0x00461120` | [x] Done | `math3d.cpp` |
| `MATH3D_ZYXtoXYZf` | `0x0045f9d0` / `0x00461180` | [x] Done | `math3d.cpp` |
| `MATH3D_AngleDifff` | `0x0045fa20` / `0x004611d0` | [x] Done | `math3d.cpp` |
| `MATH3D_CheckAngleInRange` | `0x0045fa60` / `0x00461210` | [x] Done | `math3d.cpp` |
| `MATH3D_NearestPointOnPlane` | `0x0045fb40` / `0x004612f0` | [x] Done | `math3d.cpp` |
| `MATH3D_IntersectLineAndPlane` | `0x0045fba0` / `0x00461350` | [x] Done | `math3d.cpp` |
| `MATH3D_NearestPointOnLine` | `0x0045fc90` / `0x00461440` | [x] Done | `math3d.cpp` |
| `MATH3D_DistanceFromPointToLineSegment` | `0x0045fdb0` / `0x00461560` | [x] Done | `math3d.cpp` |
| `MATH3D_AngleBetweenVectorsf` | `0x0045fe20` / `0x004615d0` | [x] Done | `math3d.cpp` |
| `MATH3D_ConvertAngleToVector` | `0x0045feb0` / `0x00461660` | [x] Done | `math3d.cpp` |
| `MATH3D_EulerFromPosToPos` | `0x0045ff00` / `0x004616b0` | [x] Done | `math3d.cpp` |
| `MATH3D_ClampAngleInRange` | `0x0045ffc0` / `0x00461770` | [x] Done | `math3d.cpp` |
| `MATH3D_AngleMoveTowardf` | `0x00460060` / `0x00461810` | [x] Done | `math3d.cpp` |
| `MATH3D_RelativePositionf` | `0x00460120` / `0x004618d0` | [x] Done | `math3d.cpp` |
| `MATH3D_ConeDetectf` | `0x00460190` / `0x00461940` | [x] Done | `math3d.cpp` |
| `MATH3D_Solve2BoneIK` | `0x00460270` / `0x00461a20` | [x] Done | `math3d.cpp` |
| `MATH3D_CheckMatrixAxisAlignment` | `0x00460500` / `0x00461cb0` | [x] Done | `math3d.cpp` |
- **Notes**: Added `cdc::Vector::Len4()` in `src/cdc/runtime/cdcMath/Math.h`; replaced manual `MATH3D_IntersectLineAndPlane` extern in `cameracollide.cpp` with `#include "game/math3d.h"`.

---

### FootLockController / HandLockController (`src/game/anim/footlockcontroller.h`, `src/game/anim/footlockcontroller.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `FootLockController::Deactivate` | `0x00477bf0` / `0x00479530` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::IsActive` | `0x00477c00` / `0x00479540` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::SetSlideLock` | `0x00477c10` / `0x00479580` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::Reposition` | `0x00477c30` / `0x004795a0` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::SetHipLimits` | `0x00477d80` / `0x004796f0` | [x] Done | `footlockcontroller.cpp` |
| `HandLockController::SetLockPointCallback` | `0x00477d80` / `0x004796f0` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::DeactivateWithoutInterp` | `0x00477da0` / `0x00479710` | [x] Done | `footlockcontroller.cpp` |
| `HandLockController::Deactivate` | `0x00477dc0` / `0x00479730` | [x] Done | `footlockcontroller.cpp` |
| `HandLockController::IsActive` | `0x00477de0` / `0x00479750` | [x] Done | `footlockcontroller.cpp` |
| `HandLockController::SetLockPoint` | `0x00477df0` / `0x00479760` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::SkipSecondaryIkThisFrame` | `0x00477e10` / `0x00479780` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::RelocateLockPoint` | `0x00477e20` / `0x00479790` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::AdvanceInterp` | `0x00477e40` / `0x004797b0` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::FootLockController` | `0x00477fd0` / `0x00479940` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::FindLockPoint` | `0x004780f0` / `0x00479a60` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::Activate` | `0x004783f0` / `0x00479d60` | [x] Done | `footlockcontroller.cpp` |
| `HandLockController::HandLockController` | `0x00478450` / `0x00479dc0` | [x] Done | `footlockcontroller.cpp` |
| `HandLockController::CallbackImpl` | `0x00478540` / `0x00479eb0` | [x] Done | `footlockcontroller.cpp` |
| `HandLockController::HelperCallbackImpl` | `0x00478a00` / `0x0047a370` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::SolveIK` | `0x00478ab0` / `0x0047a420` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::SetBones` | `0x00479250` / `0x0047abc0` | [x] Done | `footlockcontroller.cpp` |
| `HandLockController::Callback` | `0x00479810` / `0x0047b180` | [x] Done | `footlockcontroller.cpp` |
| `HandLockController::HelperCallback` | `0x00479830` / `0x0047b1a0` | [x] Done | `footlockcontroller.cpp` |
| `FootLockController::Apply` | `0x00479850` / `0x0047b1c0` | [x] Done | `footlockcontroller.cpp` |
| `HandLockController::Activate` | `0x004798b0` / `0x0047b220` | [x] Done | `footlockcontroller.cpp` |
- **Globals & Structs Added**: `g_useSecondaryIK` (`0x010fc358`), `g_useToePitch` (`0x010fc359`); `LimbLockController` (`0x04`), `FootLockController` (`0x110`), `HandLockController` (`0x100`) in `src/game/anim/footlockcontroller.h`; `G2AnimSegValue` (`0x40`), `AnimController` (`0x70`), `AnimProcessor` (`0x5f0`), `AnimComponent` (`0x14`) in `src/game/anim/anim.h`; `cdc::` math methods (`Quat`, `Matrix`, `Vector3`, `Slerp`, `OrthonormalInverse3x4`) in `src/cdc/runtime/cdcMath/Math.h`; exposed `Player` controller pointers (`0xd0c`–`0xd1c`) and `isStuckToGround` (`0xfa0`) in `src/game/player/player.h`.

---

### RNodeController (`src/game/anim/rnodecontroller.h`, `src/game/anim/rnodecontroller.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `cdc::Quat::Build(Vector3, float)` | `0x005df360` / `0x005e1d90` | [x] Done | `cdcMath/Math.h` |
| `RNodeController::RNodeController` | `0x004799d0` / `0x0047b340` | [x] Done | `rnodecontroller.cpp` |
| `RNodeController::SetSlewTarget` | `0x00479a80` / `0x0047b3f0` | [x] Done | `rnodecontroller.cpp` |
| `RNodeController::DeactivateSlewing` | `0x00479ab0` / `0x0047b420` | [x] Done | `rnodecontroller.cpp` |
| `RNodeController::Deactivate` | `0x00479af0` / `0x0047b460` | [x] Done | `rnodecontroller.cpp` |
| `RNodeController::Relocate` | `0x00479b10` / `0x0047b480` | [x] Done | `rnodecontroller.cpp` |
| `RNodeController::CallbackImpl` | `0x00479b40` / `0x0047b4b0` | [x] Done | `rnodecontroller.cpp` |
| `RNodeController::Callback` | `0x0047a360` / `0x0047bcd0` | [x] Done | `rnodecontroller.cpp` |
| `RNodeController::Activate` | `0x0047a380` / `0x0047bcf0` | [x] Done | `rnodecontroller.cpp` |
| `RNodeController::SetLeaning` | `0x0047a460` / `0x0047bdd0` | [x] Done | `rnodecontroller.cpp` |
| `RNodeController::ActivateSlewing` | `0x0047a4b0` / `0x0047be20` | [x] Done | `rnodecontroller.cpp` |
- **Globals & Structs Added**: `RNodeController` (`0xd0`) in `src/game/anim/rnodecontroller.h`; exposed `InterpoBlendSlewAdjustRate` (`0x4b0`), `InterpoBlendSlewRadius` (`0x4b4`), `InterpoBlendSlewExaggeration` (`0x4b8`) on `OldRazielData` and typed `Player` controller pointers (`0xd0c`–`0xd1c`) in `src/game/player/player.h`.

---

### AnimPatternVM (`src/game/anim/animpatternvm.h`, `src/game/anim/animpatternvm.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `VirtualMachine::VirtualMachine` | `0x0046f570` / `0x00470ee0` | [x] Done | `animpatternvm.cpp` |
| `VirtualMachine::PushMethodContext` | `0x0046f5f0` / `0x00470f60` | [x] Done | `animpatternvm.cpp` |
| `VirtualMachine::Execute` | `0x0046f650` / `0x00470fc0` | [x] Done | `animpatternvm.cpp` |
| `VirtualMachine::PopFloat` | `0x0046f9e0` / `0x00471350` | [x] Done | `animpatternvm.cpp` |
| `VirtualMachine::PopInt` | `0x0046f9f0` / `0x00471360` | [x] Done | `animpatternvm.cpp` |
| `VirtualMachine::PushFloat` | `0x0046fa00` / `0x00471370` | [x] Done | `animpatternvm.cpp` |
| `VirtualMachine::PushInt` | `0x0046fa20` / `0x00471390` | [x] Done | `animpatternvm.cpp` |
| `VirtualMachine::PushNative` | `0x0046fa20` / `0x00471390` | [x] Done | `animpatternvm.cpp` |
| `VirtualMachine::PushBool` | `0x0046fa40` / `0x004713b0` | [x] Done | `animpatternvm.cpp` |
| `VirtualMachine::~VirtualMachine` | `0x0046fa60` / `0x004713e0` | [x] Done | `animpatternvm.cpp` |
| `VirtualMachine::CallVirtualMethod` | `0x0046fab0` / `0x00471430` | [x] Done | `animpatternvm.cpp` |
- **Globals & Structs Added**: `AnimScriptObject` (`0x04`), `AnimDataValue` (`0x04`), `NativePlayer` (`0x1c`), `VirtualMachine::MethodContext` (`0x0c`), `VirtualMachine` (`0x28`), `gNativeClassTable` (`0x00f15c60`) in `src/game/anim/animpatternvm.h`.

---

### AnimProcessor (`src/game/anim/anim.h`, `src/game/anim/animprocessor.cpp`)
| Component / Range | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `AnimProcessor`, `AnimFragmentProcessor`, `AnimController`, `AnimTweaker`, `G2AnimAlphaTable`, & module helpers (131 functions) | `0x0046fad0`–`0x004779bf` / `0x00471450`–`0x00479340` | [x] Done | `animprocessor.cpp` |
| Static initializers `$E7` / `$E9` / `$E11` (`sUserTransformRotation`) | `0x00efa9a0` / `0x00efa9f0` / `0x00efaa40` | [x] Done | `animprocessor.cpp` |
- **Globals & Structs Added**: `_interpStateBlockPool` (`0x010fa300`), `_controllerPool` (`0x010fa310`), `gAnimMorphVelocityDir` (`0x010fa320`), `AnimProcessor::sUserTransformTranslation` (`0x010fa330`), `AnimProcessor::sUserTransformRotation` (`0x010fa340`), `_segValues` (`0x00f1658c`), `_segValuesAnim` (`0x010fe8a0`), `_segValuesStatic` (`0x010fe8c0`), `AnimProcessor::sNativePattern` (`0x00f15b40`), `allBones` (`0x00f013fc`); complete definitions for `AnimFragment`, `Anim`, `AnimBlend`, `AnimSequence`, `AnimTweaker`, `AnimController`, `AnimFragmentProcessor`, `AnimProcessor`, `G2AnimAlphaTable`, `G2AnimQuatInfo`, `G2AnimInterpStateBlock`, `G2AnimInterpInfo`, `G2AnimBitStream`, `Model`, `Segment`, `BoneSet` in `src/game/anim/anim.h`; `ObjectBase` (`0x08`) in `src/game/obtable.h`; `InterpoBlend` and `Player::interpoBlend` (`0xd08`) in `src/game/player/player.h`; `cdc::Vector::Len3` and `cdc::OrthonormalInverse3x3` in `src/cdc/runtime/cdcMath/Math.h`.

---

### AnimTarget (`src/game/anim/anim.h`, `src/game/anim/animtarget.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `cdc::Array::reserve` (`ArrayImpl::reserve`) | `0x00415e90` | [x] Done | `cdcSys/Array.h` |
| `AnimTarget::PickSequence` | `0x00613790` / `0x00450370` | [x] Done | `animtarget.cpp` |
| `AnimTarget::~AnimTarget` | `0x004779c0` / `0x00479340` | [x] Done | `animtarget.cpp` |
| `AnimTarget::AddSequence` | `0x00477a10` / `0x005e7d10` | [x] Done | `animtarget.cpp` |
- **Structs Added**: `cdc::Array<T>` (`0x0c`) in `src/cdc/cdcSys/Array.h`; `AnimTarget` (`0x10`) in `src/game/anim/anim.h`.

---

### Animation (`src/game/anim/anim.h`, `src/game/animation.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `cdc::Vector::operator*=` | `0x0041af40` / `0x00419f10` | [x] Done | `cdcMath/Math.h` |
| `cdc::Vector::IsZero3` | `0x005dcea0` / `0x005df8d0` | [x] Done | `cdcMath/Math.h` |
| `cdc::Euler::Euler(const Matrix&)` | `0x005dd2a0` / `0x005dfcd0` | [x] Done | `cdcMath/Math.h` |
| `cdc::Euler::SetZero` | `0x00419dd0` (PDB) | [x] Done | `cdcMath/Math.h` |
| `cdc::operator/(Vector, float)` | `0x0041a740` / `0x004196a0` | [x] Done | `cdcMath/Math.h` |
| `cdc::operator!=(Quat, Quat)` | `0x0041ae50` / `0x00419e20` | [x] Done | `cdcMath/Math.h` |
| `cdc::operator~(Quat)` | `0x0041aed0` / `0x00419ea0` | [x] Done | `cdcMath/Math.h` |
| `cdc::QuatLog` / `cdc::QuatExp` | `0x005de6b0` / `0x005e10e0`, `0x005de7c0` / `0x005e11f0` | [x] Done | `cdcMath/Math.h` |
| `cdc::Transpose` / `cdc::operator*(Matrix, Matrix)` | `0x005dd3e0` / `0x005dfe10`, `0x004125a0` | [x] Done | `cdcMath/Math.h` |
| `AnimFragment::GetTrans` | `0x0041a770` / `0x004196d0` | [x] Done | `animation.cpp` |
| `AnimFragment::GetRot` | `0x0041a7c0` / `0x00419720` | [x] Done | `animation.cpp` |
| `AnimProcessor::SetMirrorMode` | `0x0041a810` / `0x00419770` | [x] Done | `animation.cpp` |
| `AnimSequence::AnimSequence` | `0x0041bb90` / `0x0041ab60` | [x] Done | `animation.cpp` |
| `AnimSequence::operator<<` | `0x0041a830` / `0x00419790` | [x] Done | `animation.cpp` |
| `AnimSequence::GetAnim` | `0x0041a860` / `0x004197c0` | [x] Done | `animation.cpp` |
| `AnimSequence::Size` | `0x0041a880` / `0x004197e0` | [x] Done | `animation.cpp` |
| `AnimSequence::SolveTranslationRotation` | `0x0041bc30` / `0x0041ac00` | [x] Done | `animation.cpp` |
| `AnimSequenceList::AnimSequenceList` | `0x0041a890` / `0x004197f0` | [x] Done | `animation.cpp` |
| `AnimSequenceList::Add` | `0x0041a8a0` / `0x00419800` | [x] Done | `animation.cpp` |
| `AnimSequenceList::Size` | `0x00419810` (PDB) | [x] Done | `animation.cpp` |
| `ANIM_MinimumErrorSequence` | `0x00419a80` (PDB) | [x] Done | `animation.cpp` |
| `GetNextThreeBits` | `0x0041ab10` / `0x00419a90` | [x] Done | `animation.cpp` |
| `ANIM_GetRotationAtTime` | `0x0041ab70` / `0x00419af0` | [x] Done | `animation.cpp` |
| `ANIM_HasRootMotion` | `0x0041abc0` / `0x00419b40` | [x] Done | `animation.cpp` |
| `ANIM_AnimBlendFromIndex` | `0x0041acf0` / `0x00419c70` | [x] Done | `animation.cpp` |
| `ANIM_GetTranslationFromBlendId` | `0x0041ad20` / `0x00419ca0` | [x] Done | `animation.cpp` |
| `ANIM_GetRotationFromBlendId` | `0x0041adb0` / `0x00419d30` | [x] Done | `animation.cpp` |
| `ANIM_GetTranslationAtTime` | `0x0041b090` / `0x0041a060` | [x] Done | `animation.cpp` |
| `ANIM_GetTransformAtTime` | `0x0041b350` / `0x0041a320` | [x] Done | `animation.cpp` |
| `ANIM_GetAnimBlendTransformAtTime` | `0x0041b780` / `0x0041a750` | [x] Done | `animation.cpp` |
| `AnimComponent::AnimComponent` | `0x0041af70` / `0x00419f40` | [x] Done | `animation.cpp` |
| `AnimComponent::~AnimComponent` | `0x0041b020` / `0x00419ff0` | [x] Done | `animation.cpp` |
| `AnimComponent::PlayAnimation` | `0x0041a8b0` / `0x00419820` | [x] Done | `animation.cpp` |
| `AnimComponent::PlayHostedAnimation` | `0x0041a8e0` / `0x00419850` | [x] Done | `animation.cpp` |
| `AnimComponent::Stop` | `0x0041a910` / `0x00419880` | [x] Done | `animation.cpp` |
| `AnimComponent::IsAnimationPlaying` | `0x0041a940` / `0x004198b0` | [x] Done | `animation.cpp` |
| `BlendProcessor::UpdateStoredFrame` | `0x0041a9c0` / `0x00419930` | [x] Done | `animation.cpp` |
| `BlendProcessor::NextKeyframe` | `0x0041aa10` / `0x00419980` | [x] Done | `animation.cpp` |
| `BlendProcessor::NextKeyframeTimeDelta` | `0x0041aa90` / `0x00419a00` | [x] Done | `animation.cpp` |
| `BlendProcessor::ApplyRagdoll` | `0x0041c230` / `0x0041b200` | [x] Done | `animation.cpp` |
| `BlendProcessor::BuildTransforms` | `0x0041cad0` / `0x0041baa0` | [x] Done | `animation.cpp` |
- **Globals & Structs Added**: `AnimSequenceList` (`0x14`), `BlendProcessor` (`0x04`) in `src/game/anim/anim.h`; `Body`, `RagdollBone` (`0xc0`), `Ragdoll` (`0xb70`), `RagdollClientBone` (`0x20`), `RagdollClient` (`0x130`) in `src/game/ragdoll.h`; resized `_segValuesStatic` to 180 entries in `src/game/anim/animprocessor.cpp`.

---

### AnimationPatterns (`src/game/anim/anim.h`, `src/game/animationpatterns.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `AnimPattern::Process` | `0x0049a3a0` (PDB) | [x] Done | `anim.h` |
| `AnimPattern::Exit` | `0x0049a3a0` (PDB) | [x] Done | `anim.h` |
| `AnimPattern_RunAndJump::RunToEdge` | `0x0041cdd0` / `0x0041bda0` | [x] Done | `animationpatterns.cpp` |
| `AnimPattern_RunAndJump::JumpToEdge` | `0x0041cf60` / `0x0041bf30` | [x] Done | `animationpatterns.cpp` |
| `AnimPattern_RunAndJump::Entry` | `0x0041d020` / `0x0041bff0` | [x] Done | `animationpatterns.cpp` |
| `AnimPattern_RunToSlide::Entry` | `0x0041d0c0` / `0x0041c090` | [x] Done | `animationpatterns.cpp` |
| `AnimPattern_SlopeJumpToLedge::Entry` | `0x0041d2f0` / `0x0041c2c0` | [x] Done | `animationpatterns.cpp` |
| `AnimPattern_SlopeBackJumpToLedge::Entry` | `0x0041d470` / `0x0041c440` | [x] Done | `animationpatterns.cpp` |
- **Globals & Structs Added**: `AnimPattern_RunAndJump`, `AnimPattern_RunToSlide`, `AnimPattern_SlopeJumpToLedge`, `AnimPattern_SlopeBackJumpToLedge`, `gAnimPattern_RunAndJump` (`0x00f127e8`), `gAnimPattern_RunToSlide` (`0x00f127ec`), `gAnimPattern_SlopeJumpToLedge` (`0x00f127f0`), `gAnimPattern_SlopeBackJumpToLedge` (`0x00f127f4`); wired `AnimProcessor::sNativePattern` (`0x00f15b40`) in `src/game/anim/animprocessor.cpp`; `AnimFragmentTable` (`0x24`) and `OldRazielData::animFragmentTable` (`0xbac`) in `src/game/player/player.h`.

---

### G2 Subsystem (`src/game/g2/poolmmg2.h`, `poolmmg2.cpp`, `quatg2.h`, `quatg2.cpp`, `timerg2.h`, `timerg2.cpp`, `instncg2.h`, `instncg2.cpp`, `emulateg2.h`, `emulateg2.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `G2PoolMem_ResetPool` | `0x004dffd0` / `0x004e1b00` | [x] Done | `poolmmg2.cpp` |
| `G2PoolMem_Allocate` | `0x004e0000` / `0x004e1b30` | [x] Done | `poolmmg2.cpp` |
| `G2PoolMem_Free` | `0x004e0030` / `0x004e1b60` | [x] Done | `poolmmg2.cpp` |
| `G2PoolMem_InitPool` | `0x004e0060` / `0x004e1b90` | [x] Done | `poolmmg2.cpp` |
| `G2Quat_ToMatrixf` | `0x004e00f0` / `0x004e1c20` | [x] Done | `quatg2.cpp` |
| `G2EulerAngles_FromMatrixf` | `0x004e0120` / `0x004e1c50` | [x] Done | `quatg2.cpp` |
| `G2Quat_ToEuler` | `0x004e01e0` / `0x004e1d10` | [x] Done | `quatg2.cpp` |
| `G2Quat_FromEulerf` | `0x004e0220` / `0x004e1d50` | [x] Done | `quatg2.cpp` |
| `G2Quat_FromMatrixf` | `0x004e0280` / `0x004e1db0` | [x] Done | `quatg2.cpp` |
| `G2Quat_Slerp` | `0x004e02b0` / `0x004e1de0` | [x] Done | `quatg2.cpp` |
| `G2Timer_GetFrameTime` | `0x004e02e0` / `0x004e1e10` | [x] Done | `timerg2.cpp` |
| `G2EmulationInit` | `0x004de560` / `0x004e0090` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceToInstanceSwitchAnimation` | `0x004de670` / `0x004e01b0` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceSwitchAnimation` | `0x004de730` / `0x004e0270` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceToInstanceSwitchAnimationCharacter` | `0x004de7e0` / `0x004e0320` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceSetAnimation` | `0x004de8b0` / `0x004e03f0` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceSetAnimationLastFrame` | `0x004de960` / `0x004e04a0` | [x] Done | `emulateg2.cpp` |
| `G2EmulationSetAnimation` | `0x004de9d0` / `0x004e0510` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceSetMode` | `0x004dea10` / `0x004e0550` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceSetAnimSpeed` | `0x004dea60` / `0x004e05a0` | [x] Done | `emulateg2.cpp` |
| `G2EmulationSetControllerAlpha` | `0x004dea90` / `0x004e05d0` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceQueryAnimation` | `0x004dead0` / `0x004e0610` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceQueryAnimLength` | `0x004deaf0` / `0x004e0630` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceEventAnimPlaying` | `0x004deb30` / `0x004e0670` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceSetEventAnimPlaying` | `0x004deb60` / `0x004e06a0` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceQueryMode` | `0x004deb90` / `0x004e06d0` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceSetStartAndEndSegment` | `0x004debd0` / `0x004e0710` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceSetTotalSections` | `0x004dec00` / `0x004e0740` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceInitSection` | `0x004dec50` / `0x004e0790` | [x] Done | `emulateg2.cpp` |
| `G2EmulationSetInterpController_Vector` | `0x004dec80` / `0x004e07c0` | [x] Done | `emulateg2.cpp` |
| `G2EmulationSetMode` | `0x004decd0` / `0x004e0810` | [x] Done | `emulateg2.cpp` |
| `G2EmulationQueryAnimation` | `0x004ded20` / `0x004e0860` | [x] Done | `emulateg2.cpp` |
| `G2EmulationSetStartAndEndSegment` | `0x004ded50` / `0x004e0890` | [x] Done | `emulateg2.cpp` |
| `G2EmulationSetTotalSections` | `0x004ded90` / `0x004e08d0` | [x] Done | `emulateg2.cpp` |
| `G2EmulationQueryInstanceAnimation` | `0x004deda0` / `0x004e08e0` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstancePlayAnimation` | `0x004dedc0` / `0x004e0900` | [x] Done | `emulateg2.cpp` |
| `G2EmulatePlayAnimation` | `0x004dede0` / `0x004e0920` | [x] Done | `emulateg2.cpp` |
| `G2EmulationInstanceQueryFrame` | `0x004dee00` / `0x004e0940` | [x] Done | `emulateg2.cpp` |
| `G2EmulationQueryFrame` | `0x004dee30` / `0x004e0970` | [x] Done | `emulateg2.cpp` |
| `G2Instance_Reset` | `0x004702f0` | [x] Done | `instncg2.cpp` |
| `G2Instance_GetKeylist` | `0x004dee70` / `0x004e09a0` | [x] Done | `instncg2.cpp` |
| `G2Instance_GetKeylistFromObject` | `0x004deea0` / `0x004e09d0` | [x] Done | `instncg2.cpp` |
| `G2Instance_BuildClothTransforms` | `0x004deed0` / `0x004e0a00` | [x] Done | `instncg2.cpp` |
| `G2Instance_BuildVirtualTransforms` | `0x004deef0` / `0x004e0a20` | [x] Done | `instncg2.cpp` |
| `G2Instance_NextKeyframe` | `0x004defd0` / `0x004e0b00` | [x] Done | `instncg2.cpp` |
| `G2Instance_GetNumSections` | `0x004df020` / `0x004e0b50` | [x] Done | `instncg2.cpp` |
| `_G2Instance_RebuildAnimatedTransforms` | `0x004df060` / `0x004e0b90` | [x] Done | `instncg2.cpp` |
| `G2Instance_SetTransformsToIdentity` | `0x004df4b0` / `0x004e0fe0` | [x] Done | `instncg2.cpp` |
| `_G2Instance_BuildFacadeTransforms` | `0x004df760` / `0x004e1290` | [x] Done | `instncg2.cpp` |
| `_G2Instance_RebuildNonAnimatedTransforms` | `0x004dfa40` / `0x004e1570` | [x] Done | `instncg2.cpp` |
| `G2Instance_BuildTransforms` | `0x004dfc60` / `0x004e1790` | [x] Done | `instncg2.cpp` |
| `G2Instance_RebuildTransforms` | `0x004dff40` / `0x004e1a70` | [x] Done | `instncg2.cpp` |
| `G2Instance_BuildTransformsForList` | `0x004dff60` / `0x004e1a90` | [x] Done | `instncg2.cpp` |
- **Structs, Globals & Math Helpers Added**: `G2PoolMemPool` (`0x10`) in `src/game/g2/poolmmg2.h`; unified `_G2EulerAngles_Type` (`0x10`) in `src/game/g2/quatg2.h` across `anim.h`, `animprocessor.cpp`, `cameracinematic.cpp`, and `math3d.cpp`; added `cdc::Quat::Quat(const cdc::Euler&)` (`0x005de3d0`) and `cdc::Matrix::RotX`/`RotY`/`RotZ` (`0x005dd8d0`/`0x005dd980`/`0x005dda20`) in `src/cdc/runtime/cdcMath/Math.h`; `G2AlphaTables[8]` (`0x010fe7c0`), `VirtSegment` (`0x40`) in `src/game/anim/anim.h`; `int16_t` `Object::sectionA/B/C` (`src/game/obtable.h`), `int16_t` `Instance::ParentLinkNode/linkMarkerIndex` (`src/game/instance.h`), `Player::currentRope` (`0xf5c`, `src/game/player/player.h`), and `GameTracker::activeCinematic` (`0x42c`, `src/game/main.h`).

---

### AnimationSection (`src/game/resolve/resolvesection.h`, `src/game/resolve/animationsection.h`, `src/game/resolve/animationsection.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `AnimationSection::StartResource` | `0x005b97a0` / `0x005bc110` | [x] Done | `animationsection.cpp` |
| `AnimationSection::HandleResourceData` | `0x005b97d0` / `0x005bc140` | [x] Done | `animationsection.cpp` |
| `AnimationSection::ReleaseResource` | `0x005b9800` / `0x005bc170` | [x] Done | `animationsection.cpp` |
| `AnimationSection::HandleResourceCancel` | `0x005b9800` / `0x005bc170` | [x] Done | `animationsection.cpp` |
| `AnimationSection::HandleResourceEnd` | `0x004693a0` / `0x0055d060` | [x] Done | `animationsection.cpp` |
| `AnimationSection::GetBasePointer` | `0x005b9810` / `0x005bc180` | [x] Done | `animationsection.cpp` |
| `AnimationSection::GetSize` | `0x005b9820` / `0x005bc190` | [x] Done | `animationsection.cpp` |
| `AnimationSection::GetRefCount` | `0x005b9840` / `0x005bc1b0` | [x] Done | `animationsection.cpp` |
| `AnimationSection::FindResourceA` | `0x005b9850` / `0x005bc1c0` | [x] Done | `animationsection.cpp` |
- **Structs Added**: `SectionType`, `SectionInfo` (`0x14`), `ResolveSection` (`0x04`) in `src/game/resolve/resolvesection.h`; `AnimationSection` (`0x04`, vtable `0x00f0614c`) in `src/game/resolve/animationsection.h`.

---

### Collision (`src/game/collide.h`, `src/game/collide.cpp`, `src/game/camera/cameracollide.h`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `cdc::operator%` | `0x00423ff0` / `0x00423060` | [x] Done | `collide.cpp` |
| `MTriangle::GetNormal` | `0x00424040` / `0x004230b0` | [x] Done | `collide.cpp` |
| `VertexInt16::operator cdc::Vector3` | `0x004240b0` / `0x00423120` | [x] Done | `collide.cpp` |
| `Mesh::GetTriangle` | `0x00424130` / `0x004231a0` | [x] Done | `collide.cpp` |
| `COLLIDE_SegmentCollisionOn` | `0x00424280` / `0x004232f0` | [x] Done | `collide.cpp` |
| `COLLIDE_SegmentCollisionOff` | `0x004242f0` / `0x00423360` | [x] Done | `collide.cpp` |
| `COLLIDE_ResetCollisionFlag` | `0x00424370` / `0x004233e0` | [x] Done | `collide.cpp` |
| `COLLIDE_SetTerrainGroupFlag` | `0x004243b0` / `0x00423420` | [x] Done | `collide.cpp` |
| `COLLIDE_GetNextDynamicMarker` | `0x004243d0` / `0x00423440` | [x] Done | `collide.cpp` |
| `COLLIDE_GetNextDynamicMarkers` | `0x00424520` / `0x00423590` | [x] Done | `collide.cpp` |
| `COLLIDE_InsertDynamicMarker` | `0x00424680` / `0x004236f0` | [x] Done | `collide.cpp` |
| `COLLIDE_InsertDynamicWorldPosMarker` | `0x00424710` / `0x00423780` | [x] Done | `collide.cpp` |
| `COLLIDE_InsertDynamicWorldPosMarkers` | `0x004247a0` / `0x00423810` | [x] Done | `collide.cpp` |
| `COLLIDE_SetDynamicWorldPosMarker` | `0x004249c0` / `0x00423a30` | [x] Done | `collide.cpp` |
| `COLLIDE_RelocateDynamicWorldPosMarkers` | `0x00424a30` / `0x00423aa0` | [x] Done | `collide.cpp` |
| `COLLIDE_DeleteDynamicMarker` | `0x00424ab0` / `0x00423b20` | [x] Done | `collide.cpp` |
| `COLLIDE_DeleteDynamicMarkerList` | `0x00424bb0` / `0x00423c20` | [x] Done | `collide.cpp` |
| `COLLIDE_Signals` | `0x00424c20` / `0x00423c90` | [x] Done | `collide.cpp` |
| `COLLIDE_FindCollisionFaceNormal` | `0x00424e30` / `0x00423ea0` | [x] Done | `collide.cpp` |
| `COLLIDE_CameraWithStreamSignals` | `0x00424ec0` / `0x00423f30` | [x] Done | `collide.cpp` |
| `COLLIDE_InstanceListWithSignals` | `0x00425060` / `0x004240d0` | [x] Done | `collide.cpp` |
| `COLLIDE_UpdateAllTransformsf` | `0x004252b0` / `0x00424320` | [x] Done | `collide.cpp` |
| `COLLIDE_MoveAllTransformsf` | `0x00425390` / `0x00424400` | [x] Done | `collide.cpp` |
| `COLLIDE_GetHMarkerTransformFromID` (5-arg) | `0x00425450` / `0x004244c0` | [x] Done | `collide.cpp` |
| `COLLIDE_GetHMarkerTransformFromID` (4-arg) | `0x00425720` / `0x00424790` | [x] Done | `collide.cpp` |
- **Structs & Header Fixes Added**: `VertexInt16` (`0x06`), `SegmentResult` (`0x08`), `SignalResults` (`0x0c`), `HMarker` (`0x20`), `HPrim` (`0x08`), `HModel` (`0x10`), `CollideInfo` (`0x50`), `Signal` (`0xd0`), `StreamUnitPortal` (`0xa0`), `Terrain` (`0x68`) in `src/game/collide.h`; `IndexedFace::GetSignalIndex`, `MTriangle::GetNormal`, `Mesh::CollideSegment`, `TerrainGroup::flags` (`0x20`) in `src/game/camera/cameracollide.h`; `int16_t` `Object::numModels/numAnims/numAnimPatterns` in `src/game/obtable.h`; `int16_t` `BaseInstance::currentStreamUnitID` in `src/game/instance.h`.

---

### Legacy Physics (`src/game/physicslegacy.h`, `src/game/physicslegacy.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `PHYSICS_ForceSetWater` | `0x00462270` / `0x00463c30` | [x] Done | `physicslegacy.cpp` |
| `PHYSICS_SetVelFromZRot` | `0x00462310` / `0x00463cd0` | [x] Done | `physicslegacy.cpp` |
| `PHYSICS_FindAFromDAndT` | `0x00462340` / `0x00463d00` | [x] Done | `physicslegacy.cpp` |
| `PHYSICS_FindVFromAAndD` | `0x00462370` / `0x00463d30` | [x] Done | `physicslegacy.cpp` |
| `PHYSICS_StopAcceleratingIfCloseToTargetVelocity` | `0x004623a0` / `0x00463d60` | [x] Done | `physicslegacy.cpp` |
| `PhysicsMove` | `0x004624b0` / `0x00463e70` | [x] Done | `physicslegacy.cpp` |
| `PHYSICS_SetVelFromRot` | `0x00462540` / `0x00463f00` | [x] Done | `physicslegacy.cpp` |
| `PHYSICS_SetVAndAFromRot` | `0x004625e0` / `0x00463fa0` | [x] Done | `physicslegacy.cpp` |
| `PhysicsMoveLocalZClamp` | `0x00462750` / `0x00464110` | [x] Done | `physicslegacy.cpp` |
| `PhysicsMoveLocalFall` | `0x00462840` / `0x00464200` | [x] Done | `physicslegacy.cpp` |

---

### Signal (`src/game/signal.h`, `src/game/signal.cpp`, `src/game/collide.h`, `src/game/camera/camera.h`, `src/game/instance.h`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `SIGNAL_HandleStreamLevelBaseCam` | `0x00467250` / `0x00468c10` | [x] Done | `signal.cpp` |
| `SIGNAL_HandleStreamLevel` | `0x004672d0` / `0x00468c90` | [x] Done | `signal.cpp` |
| `SIGNAL_HandleOutSignal` | `0x00467490` / `0x00468e50` | [x] Done | `signal.cpp` |
| `SIGNAL_HandleSignal` | `0x004675a0` / `0x00468f60` | [x] Done | `signal.cpp` |
| `SIGNAL_IsStreamSignal` | `0x004679d0` / `0x00469390` | [x] Done | `signal.cpp` |
| `SIGNAL_FindSignal` | `0x004679e0` / `0x004693a0` | [x] Done | `signal.cpp` |
| `SIGNAL_FindSignalStream` | `0x00467a20` / `0x004693e0` | [x] Done | `signal.cpp` |
| `SIGNAL_FindSignalEvent` | `0x00467a60` / `0x00469420` | [x] Done | `signal.cpp` |
| `SIGNAL_OutOfWater` | `0x00467aa0` / `0x00469460` | [x] Done | `signal.cpp` |
| `SIGNAL_InWater` | `0x00467af0` / `0x004694b0` | [x] Done | `signal.cpp` |
| `SIGNAL_ClearResetSignals` | `0x00467b40` / `0x00469500` | [x] Done | `signal.cpp` |
| `SIGNAL_ResetSignals` | `0x00467b60` / `0x00469520` | [x] Done | `signal.cpp` |
| `SIGNAL_AddSignalToReset` | `0x00467ba0` / `0x00469560` | [x] Done | `signal.cpp` |
| `SIGNAL_FixStreamSignal` | `0x00467be0` / `0x004695a0` | [x] Done | `signal.cpp` |
- **Globals & Structs Added**: `ResetSignalArray[48]` (`0x010f0da8` / `0x010f1ba8`), `NumSignalsToReset` (`0x010f0f28` / `0x010f1d28`), `dtp::UnitData` (`0x1dc`, nested `FSFXLink` `0x0c` & `baseCamera` `0x18`), `AttackWaveRuntime` (`0x290`), and `SignalResetStruct` (`0x08`) in `src/game/signal.h`; `emergencyLoadingCamDataPtr` (`0x010fc590` / `0x010fd790`), `CAMERA_Save` (`0x0047b060` / `0x0047ca00`), `CAMERA_ClearNextCamData` (`0x0047b100` / `0x0047caa0`) in `src/game/camera/camera.h`; `Signal::splineCamParams` typed as `SplineCameraLevelData` in `src/game/collide.h`; `INSTANCE_Post` declaration moved to `src/game/instance.h`.

---

### Multibody Collision — CollideSegment & Mesh (`src/game/Multibody/collision/CollideSegment.h`, `src/game/Multibody/collision/CollideSegment.cpp`, `src/game/Multibody/collision/Mesh.cpp`, `src/game/camera/cameracollide.h`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `CollideSegmentAndSphere` | `0x004fd850` / `0x004ff550` | [x] Done | `CollideSegment.cpp` |
| `CollideSegmentAndTri` | `0x004fd9b0` / `0x004ff6b0` | [x] Done | `CollideSegment.cpp` |
| `CollideSegmentAndAlignedBox` | `0x004fdb80` / `0x004ff880` | [x] Done | `CollideSegment.cpp` |
| `CollideSegmentAndBox` | `0x004fdd10` / `0x004ffa10` | [x] Done | `CollideSegment.cpp` |
| `CollideSegmentAndCapsule` | `0x004fde00` / `0x004ffb00` | [x] Done | `CollideSegment.cpp` |
| `TestAlignedBoxAndAlignedBox` | `0x00502ea0` / `0x00504b40` | [x] Done | `Mesh.cpp` |
| `Mesh::Query` | `0x00502f10` / `0x00504bb0` | [x] Done | `Mesh.cpp` |
| `Mesh::CollideSegment` (IndexedFace array) | `0x005030a0` / `0x00504d40` | [x] Done | `Mesh.cpp` |
| `Mesh::CollideSegment` (KDTree) | `0x00503350` / `0x00504ff0` | [x] Done | `Mesh.cpp` |
- **Structs & Types Added**: `CollideCode`, `MSphere` (`0x20`), `MBox` (`0x30`) in `src/game/Multibody/collision/CollideSegment.h`; `BBox` (`0x20`), `KDNode` (`0x0c`), and full `Mesh` (`0x50`) layout + declarations in `src/game/camera/cameracollide.h`.

---

### Multibody Collision — CollideUtils, CollideSphere, CollidePlane, CollideCapsule, CollideMesh (`src/game/Multibody/collision/`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `CrossTrick` | `0x00501c40` / `0x004fd260` | [x] Done | `CollideUtils.cpp` |
| `LineLineMidpoint` | `0x00501ca0` / `0x00503940` | [x] Done | `CollideUtils.cpp` |
| `TestSegmentAndBox` | `0x00501dd0` / `0x00503a70` | [x] Done | `CollideUtils.cpp` |
| `ClipPolyToPlane` (`cdc::Vector3*`) | `0x00501f10` / `0x00503bb0` | [x] Done | `CollideUtils.cpp` |
| `ClipPolyToPlane` (`ClipPoint*`) | `0x005021d0` / `0x00503e70` | [x] Done | `CollideUtils.cpp` |
| `PointToSegmentDistance` | `0x00502530` / `0x005041d0` | [x] Done | `CollideUtils.cpp` |
| `PointToAlignedBoxDistance` | `0x005026d0` / `0x00504370` | [x] Done | `CollideUtils.cpp` |
| `PointToBoxDistance` | `0x00502800` / `0x005044a0` | [x] Done | `CollideUtils.cpp` |
| `TestPointAndBox` | `0x00502a50` / `0x005046f0` | [x] Done | `CollideUtils.cpp` |
| `SegmentToSegmentDistance` | `0x00502b00` / `0x005047a0` | [x] Done | `CollideUtils.cpp` |
| `CollideSphereAndSphere` | `0x004fe270` / `0x004fff70` | [x] Done | `CollideSphere.cpp` |
| `CollideSphereAndBox` | `0x004fe3a0` / `0x005000a0` | [x] Done | `CollideSphere.cpp` |
| `CollideSphereAndPlane` | `0x004fd100` / `0x004fee00` | [x] Done | `CollidePlane.cpp` |
| `CollideCapsuleAndPlane` | `0x004fd1d0` / `0x004feed0` | [x] Done | `CollidePlane.cpp` |
| `CollideBoxAndPlane` | `0x004fd350` / `0x004ff050` | [x] Done | `CollidePlane.cpp` |
| `CollideCapsuleAndSphere` | `0x004fcae0` / `0x004fe7e0` | [x] Done | `CollideCapsule.cpp` |
| `CollideCapsuleAndCapsule` | `0x004fcc10` / `0x004fe910` | [x] Done | `CollideCapsule.cpp` |
| `CollideMeshAndSphere` | `0x004fcd40` / `0x004fea40` | [x] Done | `CollideMesh.cpp` |
| `CollideMeshAndBox` | `0x004fcea0` / `0x004feba0` | [x] Done | `CollideMesh.cpp` |
| `CollideMeshAndCapsule` | `0x004fcfd0` / `0x004fecd0` | [x] Done | `CollideMesh.cpp` |
- **Structs & Helpers Added**: `ClipPoint` (`0x20`), `CPoint` (`0x30`), `OBox` (`0xc0`), and `MultibodyCollision` helpers in `src/game/Multibody/collision/CollideUtils.h`; matching headers in `CollideSphere.h`, `CollidePlane.h`, `CollideCapsule.h`, `CollideMesh.h`.

---

### Multibody Collision — CollideTriAndSphere, CollideTriAndCapsule, CollideSweptSphere (`src/game/Multibody/collision/`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `CollideTriAndSphere` | `0x005012d0` / `0x00502fd0` | [x] Done | `CollideTriAndSphere.cpp` |
| `ComputeEdgeContact` | `0x005009b0` / `0x005026b0` | [x] Done | `CollideTriAndCapsule.cpp` |
| `CollideTriAndCapsule` | `0x00500ac0` / `0x005027c0` | [x] Done | `CollideTriAndCapsule.cpp` |
| `Corner` | `0x004fe5c0` / `0x005002c0` | [x] Done | `CollideSweptSphere.cpp` |
| `CollideSweptSphereAndTriangle` | `0x004fe620` / `0x00500320` | [x] Done | `CollideSweptSphere.cpp` |
| `CollideSweptSphereAndSphere` | `0x004fe9d0` / `0x005006d0` | [x] Done | `CollideSweptSphere.cpp` |
| `CollideSweptSphereAndAlignedBox` | `0x004fea30` / `0x00500730` | [x] Done | `CollideSweptSphere.cpp` |
| `CollideSweptSphereAndBox` | `0x004fed10` / `0x00500a10` | [x] Done | `CollideSweptSphere.cpp` |
- **Globals & Headers Added**: `CollideTriAndSphere.h`, `CollideTriAndCapsule.h`, `CollideSweptSphere.h`; diagnostic globals `gadj` (`0x01116150` / `0x01117300`), `gv0` (`0x01116160` / `0x01117310`), `gs` (`0x01116170` / `0x01117320`), `gv2` (`0x01116180` / `0x01117330`), `gt` (`0x01116190` / `0x01117340`), `gv1` (`0x011161a0` / `0x01117350`); updated `CollideMesh.cpp` includes.

### Multibody Collision — CollideTriAndBox, CollideBoxAndCapsule, CollideBoxAndBox (`src/game/Multibody/collision/`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `TriAndBox::ComputeBoxFaceContact` | `0x004feea0` / `0x00500ba0` | [x] Done | `CollideTriAndBox.cpp` |
| `TriAndBox::BuildBoxPolygon` | `0x004ff620` / `0x00501320` | [x] Done | `CollideTriAndBox.cpp` |
| `TriAndBox::ComputeTriFaceContact` | `0x004ffad0` / `0x005017d0` | [x] Done | `CollideTriAndBox.cpp` |
| `TriAndBox::Collide` | `0x00500000` / `0x00501d00` | [x] Done | `CollideTriAndBox.cpp` |
| `CollideTriAndBox` | `0x00500980` / `0x00502680` | [x] Done | `CollideTriAndBox.cpp` |
| `ComputeArvoContact` | `0x004fb5c0` / `0x004fd2c0` | [x] Done | `CollideBoxAndCapsule.cpp` |
| `ComputeFaceContact` | `0x004fb7a0` / `0x004fd4a0` | [x] Done | `CollideBoxAndCapsule.cpp` |
| `ComputeEdgeContact` | `0x004fbbb0` / `0x004fd8b0` | [x] Done | `CollideBoxAndCapsule.cpp` |
| `CollideBoxAndCapsule` | `0x004fbd40` / `0x004fda40` | [x] Done | `CollideBoxAndCapsule.cpp` |
| `ComputeSkewedBasis` | `0x005060a0` / `0x004fad10` | [x] Done | `CollideBoxAndBox.cpp` |
| `ComputeIncidentFace` | `0x004f91e0` / `0x004fae80` | [x] Done | `CollideBoxAndBox.cpp` |
| `ComputeFaceContact` | `0x004f9730` / `0x004fb3d0` | [x] Done | `CollideBoxAndBox.cpp` |
| `ComputeEdgeEdgeContact` | `0x004f9ed0` / `0x004fbb70` | [x] Done | `CollideBoxAndBox.cpp` |
| `CollideBoxAndBox` | `0x004fa270` / `0x004fbf10` | [x] Done | `CollideBoxAndBox.cpp` |
- **Globals & Headers Added**: `CollideTriAndBox.h`, `CollideBoxAndCapsule.h`, `CollideBoxAndBox.h`.

---

### Multibody Core — MultiBodySettings, MassProperties, Buoyancy, Body, Geometry (`src/game/Multibody/`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `cdc::Vector::IsValid` | `0x005dcfa0` / `0x005df9d0` | [x] Done | `Math.h` |
| `cdc::Quat::IsValid` | `0x005dd040` / `0x005dfa70` | [x] Done | `Math.h` |
| `MB_DrawLine` | `0x004f9160` / `0x004fac90` | [x] Done | `MultiBodySettings.cpp` |
| `MassProperties::CheckValidity` | `0x00515020` / `0x00516b10` | [x] Done | `MassProperties.cpp` |
| `MassProperties::SetZero` | `0x00515070` / `0x00516b60` | [x] Done | `MassProperties.cpp` |
| `MassProperties::SetSphere` | `0x005150b0` / `0x00516ba0` | [x] Done | `MassProperties.cpp` |
| `MassProperties::SetBox` | `0x00515110` / `0x00516c00` | [x] Done | `MassProperties.cpp` |
| `MassProperties::SetCapsule` | `0x00515230` / `0x00516d20` | [x] Done | `MassProperties.cpp` |
| `MassProperties::Translate` | `0x00515360` / `0x00516e50` | [x] Done | `MassProperties.cpp` |
| `MassProperties::Rotate` | `0x00515470` / `0x00516f60` | [x] Done | `MassProperties.cpp` |
| `MassProperties::Add` | `0x00515510` / `0x00517000` | [x] Done | `MassProperties.cpp` |
| `SphereBuoyancy` | `0x00504820` / `0x00506460` | [x] Done | `Buoyancy.cpp` |
| `TetVolume` | `0x00504920` / `0x00506560` | [x] Done | `Buoyancy.cpp` |
| `ClipConfiguration` | `0x005049d0` / `0x00506610` | [x] Done | `Buoyancy.cpp` |
| `BoxBuoyancy` | `0x00504ba0` / `0x005067e0` | [x] Done | `Buoyancy.cpp` |
| `InvertSymmetric3x3` | `0x00503770` / `0x00505410` | [x] Done | `Body.cpp` |
| `Body` & `BodyImpl` methods (client data, name, mass/sleep/damping, transforms, velocities, forces/impulses, `Clear`, `ComputeQuaternionUpdate`, `UpdatePosition`, `AttachGeometry`, `RemoveGeometry`, `AddJoint`, `RemoveJoint`) | `0x00503880..0x0050480e` / `0x00505520..0x00506451` | [x] Done | `Body.cpp` |
| `Geometry` & `GeometryImpl` methods (`GetType`, flags, category, client data, shape radii/dimensions/surface area, friction/restitution, `GetQuaternion`, `Clear`, `CheckTunnelRisk`, `AddBuoyancyForce`, `GetClosestPoint`, `CreateAABB`, `UpdatePosition`, setters/`MoveTo`) | `0x00508790..0x0050998d` / `0x0050a260..0x0050b47e` | [x] Done | `Geometry.cpp` |
- **Structs & Headers Added**: `MultiBodySettings.h`, `MassProperties.h` (`MassProperties`, `0x60`), `Buoyancy.h`, `Body.h` (`SleepProperties` `0x0c`, `TunnelReport` `0x20`, `Body`, `BodyImpl` `0x170`), `Geometry.h` (`Geometry`, `GeometryImpl` `0xa0`).

---

### Multibody Broadphase & Contact Pipeline (`src/game/Multibody/src/`)
| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `SweepAndPrune` & `SweepAndPruneImpl` (`Create`, `Destroy`, `CreateBox`, `DestroyBox`, `MoveBox`, `QueryBox`, `Relocate`, `LineProbe`, `GetMemoryUsed`, `Overlap`, `LowerBound`, `UpperBound`, `BumpTimeStamp`, `FindHits`, `*Impl`, pair helpers) | `0x00517520..0x005190ae` / `0x00519050..0x0051abd0`, `0x00611e20` | [x] Done | `SweepAndPrune.cpp` |
| `CollideSphereAndSphereWrapper`, `CollideSphereAndBoxWrapper`, `CollideSphereAndPlaneWrapper`, `CollideBoxAndBoxWrapper`, `CollideCapsuleAndSphereWrapper`, `CollideCapsuleAndBoxWrapper`, `CollideCapsuleAndCapsuleWrapper`, `CollideCapsuleAndPlaneWrapper`, `CollideBoxAndPlaneWrapper` | `0x005052b0..0x00505971` / `0x00506ef0..0x00507520` | [x] Done | `CollisionBroker.cpp` |
| `ContactPair::FitForces` | `0x00507920` / `0x005093f0` | [x] Done | `ContactCache.cpp` |
| `ComputeBasis`, `ContactJoint::Set`, `ContactJoint::ComputeJacobian` | `0x0050cd80`, `0x00507a50`, `0x00508030` / `0x0050e870`, `0x00509520`, `0x00509b00` | [x] Done | `ContactJoint.cpp` |
| `DoesJointTrumpCollision`, `ClusterContacts`, `InitColliderArray`, `CollideGeometryPair`, `DrawContactPoint`, `CollideGeometryAndMesh`, `CollideMesh`, `CollideGeometryAndGeometries`, `CollideGeometries` | `0x00505980..0x0050791f` / `0x005075c0..0x00508f70` | [x] Done | `CollisionManager.cpp` |
- **Structs & Headers Added**: `SweepAndPrune.h` (`BoxPair` `0x08`, `SAPBox` `0x50`, `EndPoint` `0x14`, `SweepAndPrune`, `SweepAndPruneImpl`), `MultibodyTypes.h` (`JointNode` `0x0c`, `JointImpl` `0x180`, `ContactNode` `0x0c`, `Contact` `0x80`, `ResponseData` `0x08`, `MeshCollection` `0x0c`, `MultibodySize` `0x1c`, `MultibodySystemImpl` `0x2130`), `CollisionBroker.h`, `ContactCache.h` (`ContactEntry` `0x30`, `ContactPair`), `ContactJoint.h` (`ContactJacobianRow` `0x40`, `ContactStepParams`, `ContactJoint` `0xf0`), `CollisionManager.h`; exported `ComputeSkewedBasis` in `CollideBoxAndBox.h`.

---

### Multibody Queries, Sweeps, Tunnels & LCP Solver (`src/game/Multibody/src/`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `LineProbeNarrowPhase` | `0x00514b20` / `0x00516610` | [x] Done | `LineProbe.cpp` |
| `MultibodySystem::LineProbeGeometries` | `0x00514db0` / `0x005168a0` | [x] Done | `LineProbe.cpp` |
| `MultibodySystem::LineProbeMeshes` | `0x00514eb0` / `0x005169a0` | [x] Done | `LineProbe.cpp` |
| `CollidePhantomAndMesh` | `0x005190b0` / `0x0051abe0` | [x] Done | `SweptSphere.cpp` |
| `CollidePhantomAndGeometries` | `0x00519760` / `0x0051b290` | [x] Done | `SweptSphere.cpp` |
| `CollidePhantoms` | `0x00519b30` / `0x0051b660` | [x] Done | `SweptSphere.cpp` |
| `Compute_fc` | `0x00519bb0` / `0x0051b6e0` | [x] Done | `TimeStep.cpp` |
| `MultibodySystemImpl::LCPSetup` | `0x00519cb0` / `0x0051b7e0` | [x] Done | `TimeStep.cpp` |
| `UpdateIslandSleep` | `0x0051a150` / `0x0051bc80` | [x] Done | `TimeStep.cpp` |
| `MultibodySystemImpl::LCPIter` | `0x0051a310` / `0x0051be40` | [x] Done | `TimeStep.cpp` |
| `MultibodySystemImpl::TimeStep` | `0x0051a5a0` / `0x0051c0d0` | [x] Done | `TimeStep.cpp` |
| `MultibodySystemImpl::TimeStepIslands` | `0x0051b2d0` / `0x0051ce00` | [x] Done | `TimeStep.cpp` |
| `RegulateNearGeometryCallback` | `0x0051b570` / `0x0051d0a0` | [x] Done | `Tunnel.cpp` |
| `MultibodySystemImpl::CheckTunnel` | `0x0051b5e0` / `0x0051d110` | [x] Done | `Tunnel.cpp` |
- **Structs & Headers Added**: `LineProbe.h` (`LineProbeGeometryData` `0x08`), `SweptSphere.h`, `Tunnel.h` (`RegulateTunnelData`); expanded `SweepAndPrune.h` (`SweepAndPrune::TestAxes`) and `MultibodyTypes.h` (`JointLimit` `0x10`, `JointMotor` `0x08`, `JointParams` `0x10`, full `JointImpl` `0x180`, `LineProbeReport` `0x40`, `MultibodySystem`, full `MultibodySystemImpl` `0x2130`).

---

### Multibody System Management (`src/game/Multibody/src/MultibodySystem.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `JointImpl::Disconnect` | `0x005155c0` / `0x005170b0` | [x] Done | `MultibodySystem.cpp` |
| `RemoveFromList<JointImpl>` | `0x00515e10` / `0x00517900` | [x] Done | `MultibodySystem.cpp` |
| `MultibodySystem::Create`, `Destroy` | `0x00517400..0x00517440` / `0x00518f30..0x00518f70` | [x] Done | `MultibodySystem.cpp` |
| `MultibodySystem::AddMeshCollection`, `RemoveMeshCollection` | `0x00515620..0x00515670` / `0x00517110..0x00517160` | [x] Done | `MultibodySystem.cpp` |
| `MultibodySystem::SetNearCallback`, `SetContactCallback`, `SetLimitCallback`, `SetJointDestructionCallback`, `SetGravity`, `SetDrawContactPoints`, `SetDrawLineProbes`, `SetContactSoftness`, `SetBaumgarte`, `SetCollisionThreshold`, `SetBoundaryThickness`, `SetContactTolerance`, `SetSleepDelay`, `SetStepIterations` | `0x005156c0..0x005158b0`, `0x005164c0` / `0x005171b0..0x005173a0`, `0x00517ff0` | [x] Done | `MultibodySystem.cpp` |
| `MultibodySystem::GetBodyID`, `GetJointID`, `QueryBox`, `QueryGeometry` | `0x005157c0..0x00515810`, `0x00516440` / `0x005172b0..0x00517300`, `0x00517f70` | [x] Done | `MultibodySystem.cpp` |
| `MultibodySystem::CreateBody`, `DestroyBody`, `CreateGeometry`, `DestroyGeometry`, `CreateJoint`, `DestroyJoint` | `0x00515e80..0x005163c0` / `0x00517970..0x00517ee0` | [x] Done | `MultibodySystem.cpp` |
| `MultibodySystem::Relocate`, `Step` | `0x00517470`, `0x00517510` / `0x00518fa0`, `0x00519040` | [x] Done | `MultibodySystem.cpp` |
| `MultibodySystemImpl::MultibodySystemImpl`, `~MultibodySystemImpl`, `CreateContactJoint`, `DestroyContactJoints`, `QueryContactCache`, `RelocateImpl`, `StoreContactForces`, `StepImpl` | `0x005158c0..0x00515ce0`, `0x005164f0..0x00517480` / `0x005173b0..0x005177d0`, `0x00518020..0x00518fb0` | [x] Done | `MultibodySystem.cpp` |
- **Structs & Headers Updated**: `Geometry.h` (`clientDestruct` two-arg signature), `MultibodyTypes.h` (`Joint` base class, `MultibodySize` full fields `0x1c`, `MultibodySystem` public API, `MultibodySystemImpl` callback/pool fields `+0x201c..+0x203c` and constructors/methods).

### Multibody Joints (`src/game/Multibody/src/Joint.cpp`)
| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `Joint` accessors, setters (`SetRevolute`..`SetShoulder`), updaters (`Update*`), limit/motor/link controls, and `JointImpl` (`IsLimitNumberValid`, `IsMotorNumberValid`, `Connect`, `Compute*Axis`, `Compute*`, `ComputeLimits`, `ComputeShoulderLimits`, `ComputeJacobian`) | `0x005099b0..0x00514640+` / `0x0050b4a0..0x00516130+` | [x] Done | `Joint.cpp` |
- **Structs & Headers Updated**: `Joint.h` (`UpdateUniversal`, `SetPulley` parameter names) and `MultibodyTypes.h` (`JointImpl::IsLimitNumberValid`, `JointImpl::IsMotorNumberValid`).

---

### Multibody ParticleString, Ragdoll & Vehicle (`src/game/Multibody/`)
| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `ParticleString` (`ParticleString`, `~ParticleString`, `Init`, `AddCollisionPlane`, `GetCollisionPlanes`, `Perturb`, `Explosion`, `Wind`, `Kick`, `SetAnimated`, `ClearAnimated`, `GetFloatingPoint1`, `GetFloatingPoint2`, `Relocate`, `Step`, `CorrectPositions`, LCP solver helpers) | `0x0051b8a0..0x0051d080`, `0x00556870..0x005569a0` / `0x0051d3d0..0x0051ebb0`, `0x00558960..0x00558a90` | [x] Done | `ParticleString.cpp` |
| `Ragdoll` (`Ragdoll`, `~Ragdoll`, `Init`, `Process`, `Explosion`, `Impulse`, bone/joint setup & pose synchronization) | `0x0051d120..0x0051db6f` / `0x0051ec50..0x0051f69f` | [x] Done | `Ragdoll.cpp` |
| `Vehicle` (`IgnoreChassis`, `WheelJointDestroyed`, `Vehicle` lifecycle, chassis/wheel setup, suspension/steering/drive step) | `0x0051db70..0x0051f480+` / `0x0051f6a0..0x00520fb0+` | [x] Done | `Vehicle.cpp` |
- **Structs & Headers Added/Updated**: `ParticleString.h` (`ParticleStringParameters` `0x34`, `ParticleString` `0x2630`), `Ragdoll.h` & `game/ragdoll.h` (`Ragdoll` `0xb70`), `Vehicle.h` (`Vehicle`), `Math.h` (`Quat::Build(from, to)`, `Quat::ConvertToAxisAngle`, `Matrix::operator*=`, `Matrix::SetCol0`).

---

### Physics Client, CharacterProxy & Rope (`src/game/Physics/`)
| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `MultibodyClient` (near/contact/limit/destruction callbacks, `MULTIBODY_*` system init/step/queries/body/geometry management, `AnimatedGeoms`, `PhysicsSoundSystem` bridge) | `0x00551950..0x00556780+` / `0x00553950..0x00558870+` | [x] Done | `MultibodyClient.cpp` |
| `CharacterProxy` (`CharacterProxy` lifecycle, capsule/contact probe step, contact filtering & pushback integration) | `0x0054ff00..0x00551940` / `0x00551f00..0x00553940` | [x] Done | `CharacterProxy.cpp` |
| `Rope` (`Rope`, `~Rope`, `Init`, `Clear`, `EmergencyCleanUp`, `InitParticleString`, `AddCollisionPlane`, `GetEndPoint1/2`, `GetBottomPoint`, `GetRopeGeometry`, `GetDistanceFromTop`, `GetMarkupEndPoints`, `AttachClimber`, `DetachClimber`, `BeginPump`/`EndPump`/`Climb`/`Rotate`/`Perturb`/`Wind`/`Kick`, `Draw`, `SetGrappler`, `UpdateUniversal`, `Relocate`, `DisconnectAnchor1/2`, `GetClimberLinearVelocity`, `GetClimberHeadingSpeed`, `Process`, `RopeJointDestroyedCallback`) | `0x005569d0..0x00559298` / `0x00558ac0..0x0055b388` | [x] Done | `Rope.cpp` |
- **Structs & Headers Added/Updated**: `MultibodyClient.h` (`PhysCollideGameData`, `GameplayGameData`, `HBox` `0x40`, `GeometryClientData` `0x10`, `AnimatedGeoms`), `Geometry.h` (`Geometry::Flags`), `CharacterProxy.h` (`CharacterContact` `0x50`, `CharacterProxy` `0x710`), `Rope.h` (`RopeRenderParameters` `0x14`, `RopeParameters` `0x80`, `Climber` `0x60`, `Rope` `0x27e0`), `instance.h` (`InstanceHandle` `0x08`); removed temporary stubs in `instncg2.cpp`.

---

### Priority 1 (Batch 1) — Player Support Foundation (`PlayerIK`, `ForceManager`, `control`, `NativePlayer`)
| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `PLAYER_SetSupportFoot`, `PLAYER_GetSupportFoot` | `0x005b4770..0x005b479c` / `0x005b7080..0x005b70ac` | [x] Done | `playerik.cpp` |
| `ForceManager::Force::Force`, `ForceManager::AddForce`, `ForceManager::ForceManager`, `ForceManager::ApplyForces` | `0x005b44e0..0x005b476c` / `0x005b6df0..0x005b707c` | [x] Done | `playerforcemanager.cpp` |
| `SetFallMaxZSpeed`, `SetFallMaxSideSpeed`, `SetImpulsePhysics`, `InitExternalForces`, `SetExternalForce`, `SetPhysics`, `ResetExternalForces`, `ResetPhysics`, `SetDropPhysics`, `PhysicsApplyMomentum`, `ApplyExternalLocalForces`, `ProcessPhysics` (replaced early stubs with full retail-verified implementations) | `0x005b2db0..0x005b36d8` / `0x005b56b0..0x005b5fd8` | [x] Done | `control.cpp` |
| `NativePlayer` (`NativePlayer`, `~NativePlayer`, `SetTarget`, `SetLastHitAngle`, `SetHPoleSwingPhase`, `SetHPoleAttachIntoSwing`, and all 58 AnimPatternVM static native callbacks: `PlayAnim`, `QueryAnim`, `StartCritical`, `EndCritical`, `DebugFlag`, `GetUseFlairMove`, `GetJumpSuccess`, `GetDetachOutcome`, `IsSurfaceBraced`, `GetPullupSurface`, `IsFastTraversing`, `IsStickLanding`, `GetFallDistance`, `GetFallForwardSpeed`, `SetAttachmentSegment`, `GetTarget`, `ChooseBestBegin/End`, `AnimSequenceBegin/End`, all 27 `JumpingFrom*`, `MirrorHack`, `LastHitAngle`, `HPoleSwingPhase`, `HPoleAttachIntoSwing`, `IsInWater`, `IsPatternMirrored`, `IsOnMotorcycle`, `IsOnForklift`, `Random`, `IsParallelToPrimitive`, `JumpingTowardBracedLedge`) | `0x005b36e0..0x005b44dc` / `0x005b5fe0..0x005b6dec` | [x] Done | `nativeplayer.cpp` |
- **Structs, Enums & Globals Added/Updated**: `ForceManager::Force` (`0x50`), `ForceManager` (`0x280`), `Force` (`0x20`), `NativePlayer` (`0x1c`), `StateObj` (`0x14`), `BasePlayerState` (`0x18`), `TopLevelPlayerState` (`0x38`), `HorizPoleState` (`0x38`), `FastTraversal` (`0x08`), `VehicleObjProp` (`0x8c`), `PlayerSM` (`0x510`, with `fastTrav` at `+0x4c` and `forceManager` at `+0x180`); enums `FootSupportEnum`, `MUD_FLAGS`, `GroundDetachMode`, `DetachOutcome`, `HangType`, `PullupSurface`, `ANIM_DIR`, `VehicleType`, full `PlayerStateID` (`0x00..0x40`); globals `ExternalForces[4]` (`0x01118720`), `ControlFlag` (`0x01117078`), `g_interpoBlendMirrorHack` (`0x011187c0`), `gRndSeed` (`0x010e591c`) / `MATH3D_rand()`; removed legacy `#pragma pack(push, 1)` on 16-byte aligned structs in `markup.h`, `player.h`, `camera.h`.

### Priority 1 (Batch 2) — Player Steering (`src/game/player/steering.h`, `src/game/player/steering.cpp`, `src/game/input/inputsystem.h`)
Original Module: `f:\tr7\game\player\steering.cpp` (`steering.obj`, `6,395 B`, 15 functions; PDB -> Retail shift: `-0x2970`, zero SecuROM redirects)

| Function | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `DecodeDirection` | `0x005b7e60` / `0x005ba7d0` | [x] Done | `steering.cpp` |
| `SteerFaceAngle` | `0x005b7f30` / `0x005ba8a0` | [x] Done | `steering.cpp` |
| `SteerMove` | `0x005b7f90` / `0x005ba900` | [x] Done | `steering.cpp` |
| `SteerMoveBackwards` | `0x005b8040` / `0x005ba9b0` | [x] Done | `steering.cpp` |
| `SteerSwimSurf` | `0x005b8150` / `0x005baac0` | [x] Done | `steering.cpp` |
| `SteerSwitchMode` | `0x005b8220` / `0x005bab90` | [x] Done | `steering.cpp` |
| `SetAnimRotationAdjustmentMaxSpeed` | `0x005b8460` / `0x005badd0` | [x] Done | `steering.cpp` |
| `SetAnimRotationZDestination` | `0x005b8470` / `0x005bade0` | [x] Done | `steering.cpp` |
| `SteerTurnTowards` | `0x005b84b0` / `0x005bae20` | [x] Done | `steering.cpp` |
| `SteerTurnTowardsDiff` | `0x005b8540` / `0x005baeb0` | [x] Done | `steering.cpp` |
| `SteerVPole` | `0x005b8620` / `0x005baf90` | [x] Done | `steering.cpp` |
| `SteerSwim` | `0x005b8720` / `0x005bb090` | [x] Done | `steering.cpp` |
| `GetAnimRotationAdjustmentVeclocity` | `0x005b8b00` / `0x005bb470` | [x] Done | `steering.cpp` |
| `SteerAdjustAnimationRotation` | `0x005b8c20` / `0x005bb590` | [x] Done | `steering.cpp` |
| `ProcessMovement` | `0x005b8d10` / `0x005bb680` | [x] Done | `steering.cpp` |
- **Structs, Enums & Globals Added/Updated**: `FilteredInput` (`0x120`, with `FilteredInput::Stick` `0x28`), `ControlMode` (`0x50`), `AnimFrameRange` (`0x06`), `DPadZone`, `InputSystem` (`0x28`), `InputSystem::Axis` (`0x0c`), `InputActionMapper` (`0x14`), `InputActionMapper::ActionResult` (`0x18`), `INPUTAXIS`, `INPUTACTION`, `G2AnimControllerTypeEnum`, `OldRazielData` swim/turn/`RootSegment`/`VertPole` fields, `Player::puppetRotToPoint` (`+0x7e0`) & `swimPitchRate` (`+0x824`), `cdc::Limit360`, `cdc::Limit180` (`0x0042b890`), `cdc::RotZ` (`0x005de4f0`), globals `adjustmentTable` (`0x011187d0`), `adjustmentMaxSpeed` (`0x011187d4`), `targetRot` (`0x011187e0`), `currentRot` (`0x011187f0`), `cycleColorIdx` (`0x01118800`).

### Priority 1 (Batch 3) — Core State Machine, Message Queue & List (`src/game/state.h`, `src/game/state.cpp`, `src/game/List.h`, `src/game/List.cpp`, `src/cdc/cdcSys/Allocator.h`)
Original Modules: `f:\tr7\game\state.cpp` (`state.obj`, `6,050 B`, 78 procs; PDB -> Retail shift: `-0x19c0`) and `f:\tr7\game\List.cpp` (`List.obj`, `199 B`, 3 procs; PDB -> Retail shift: `-0x16e0`)

| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `LIST_InsertFunc`, `LIST_DeleteFunc`, `LIST_GetFunc` | `0x0045b990..0x0045ba64` / `0x0045d070..0x0045d144` | [x] Done | `List.cpp` |
| `StateObj` (`~StateObj`, `MessageHandler`, `Process`, `Entry`, `Exit`, inline state-ID & super/sub/top accessors) | `0x00469350..0x004693a2` / `0x0046ad10..0x0046ad51`, `0x0055d060` | [x] Done | `state.cpp` |
| `CIRC_Alloc` (`circBuf[32768]` `0x010f0f30`, `circWhere` `0x00f15a6c`) | `0x00469420` / `0x0046add0` | [x] Done | `state.cpp` |
| All 41 Event/Message Payload Builders (`SetContactNotifyData`, `SetMonsterHitData`, `SetMarkerData`, `SetMonsterGrabbedData`, `SetMonsterAlarmData`, `SetMonsterNoticeData`, `SetObjectData`, `SetObjectDataI`, `SetPositionData`, `SetPositionDataV4f`, `SetPositionAtData`, `SetLookAtData`, `SetPhysicsGravityData`, `SetPhysicsEdgeData`, `SetPhysicsSwimData`, `SetPhysicsDropOffData`, `SetAnimationControllerDoneData`, `EvtSetAnimationInstanceSwitchData`, `SetModifiableStimulusData`, `SetWaterLevelData`, `SetWaterCurrentData`, `SetElectrificationData`, `SetObjectSoundData`, `SetControlInitIdleData`, `SetControlSaveDataData`, `EvtSetActionPlayHostAnimationData`, `GenericPlayHostAnimationData`, `SetCollideForceData`, `SetObjectEngagementData`, `SetMonsterAttackWaveData`, `SetObjectChuckableCollideData`, `SetObjectChuckableThrowData`, `SetFlammableSpreadData`, `SetMonsterSetPieceData`, `SetVectorData`, `GetVectorData`, `SetEnemyPanicData`, `SetAnimationExData`, `SetEnemyCollideWithPlayerData`, `SetMonsterHitObjectData`, `SetSenseTargetKilledData`, `SetObjectBulletStrikeData`, `SetObjectTargetMissedData`, `SetExternalForceData`) | `0x00469460..0x0046a18c`, `0x0046a420` / `0x0046ae10..0x0046bb3c`, `0x0046bdd0` | [x] Done | `state.cpp` |
| `MessageQueue` (`QueueEntry::Create`, `Push`, `Purge`, `PushUnique`) & C wrappers (`InitMessageQueue`, `PurgeMessageQueue`, `DeMessageQueue`, `EnMessageQueue`, `EnMessageQueueData`, `PurgeMessageQueueMessage`) | `0x004693d0`, `0x0046a190..0x0046a5b2` / `0x0046ad80`, `0x0046bb40..0x0046bf62` | [x] Done | `state.cpp` |
| `StateMachine` (`GetStateHistory`, `CreateStatePools`, `AllocState`, `AllocSubState`, `SetInitState`, `PushSubState`, `PopSubState`, `SwitchSubStates`, `InitStates`, `~StateMachine`, `FlushStates`, `SwitchStates`) & `cdc::List<StateMachine::StateNode>` (`Destruct`, `push_back`) | `0x004693b0`, `0x0046a5c0..0x0046ac8b`, `0x005f3320` / `0x0046ad60`, `0x0046bf70..0x0046c63d`, `0x005f6150` | [x] Done | `state.cpp` / `Allocator.h` |
- **Structs, Enums & Classes Added/Updated**: `cdc::Allocator` (`0x10`, exact 18-slot vtable), `cdc::FixedAllocator` (`0x28`), `cdc::Alloc`, `cdc::List<T>` (`0x04`), `NodeType` (`0x08`), `Message` (`0x08`), `MessageQueue` (`0x08`, `MQFlags`, `QueueEntry` `0x10`), polymorphic `StateObj` (`0x14`), `StateMachine` (`0x4c`, `StateNode` `0x08`), `State` (`0x34`), `DamageCategory`, `EventAnimInfo` (`0x18`), all 37 `ev*Data` structs with PDB `static_assert`s; upgraded `PlayerSM` in `player.h` to inherit `StateMachine` directly and added `InterpoBlend::ChangePlayerState` (`0x00585fb0`).

### Priority 1 (Batch 4) — Markup Manager & Markup Targeting (`src/game/markup.h`, `src/game/markup.cpp`, `src/game/WorldRep/MarkupTargeting.h`, `src/game/WorldRep/MarkupTargeting.cpp`)
Original Modules: `f:\tr7\game\markup.cpp` (`markup.obj`, `6,756 B`, 31 procs; PDB -> Retail shift: `-0x1790..-0x17b0`) and `f:\tr7\game\WorldRep\MarkupTargeting.cpp` (`MarkupTargeting.obj`, `1,657 B`, 4 procs; PDB -> Retail shift: `-0x2b20`)

| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `MarkUpBox` (`IsDynamic`, `IsEnabled`, `GetSegmentPos`, `GetSegmentExtents`, `GetFacingNormal`) | `0x0045daf0`, `0x0045e110`, `0x0045f030..0x0045f31b` / `0x0045f280`, `0x0045f8b0`, `0x004607e0..0x00460acb` | [x] Done | `markup.cpp` |
| `MarkupManager` (`MarkupManager`, `Create`, `Relocate`, `GetMarkUpBoxById`, `FreeMarkUpBox`, `CreateBox`, `MoveBox`, `AssociateInstance`, `DisAssociateInstance`, `RemoveMarkup`, `RemoveLevelMarkup`, `RemoveInstanceMarkup`, `GetMarkUp`, `FindMarkUp` x2, `CreateSAPBox`, `MoveSAPBox`, `AddMarkup`, `AddLevelMarkup`, `AddInstanceMarkup`, `UpdateInstanceMarkup`, `GetMarkUpDetected`) | `0x0045db10..0x0045df91`, `0x0045e180..0x0045f028`, `0x0045f4d0..0x0045f5eb` / `0x0045f2a0..0x0045f731`, `0x0045f920..0x004607d3`, `0x00460c80..0x00460d9b` | [x] Done | `markup.cpp` |
| Markup Helpers (`GetPlayerMarkupTuneData`, `GetGlobalMarkupTuneData`, `MARKUP_Find`, `MARKUP_FindDebug`, `MARKUP_GetDTPData`, `MARKUP_IsOrientationValid`) | `0x0045dfa0..0x0045e176`, `0x0045f320..0x0045f4ce` / `0x0045f740..0x0045f916`, `0x00460ad0..0x00460c7e` | [x] Done | `markup.cpp` |
| `GetTargetVector` (static), `TargetingQuery::Apply`, `TargetingMarkupTest::QueryTarget`, `TargetingSearch::RunTests` | `0x005d7590..0x005d7c1c` / `0x005da0b0..0x005da73c` | [x] Done | `MarkupTargeting.cpp` |
- **Structs, Enums & Globals Added/Updated**: `PolyLine` (`0x10`), retail-verified `MarkUpBox` (`0x40`, `nSegments` at `+0x30`, `associateRef` at `+0x34` with `debugColor` stripped in retail), `MarkupDTPData` (`0x08`), `GroundAttachTuneData` (`0x18`), `AirAttachTuneData` (`0x10`), `JumpTargetingTuneData` (`0x10`), `MultipleOutcomeTuneData` (`0x08`), `ExtentsTuneData` (`0x08`), `PlayerMarkupTuneData` (`0x48`), `GlobalMarkupTuneData` (`0x0c`), `GlobalMarkupTuneDataTable` (`0x6c`, added at `GlobalInfo+0x94`), `MarkupManager` (`0x2c`), `OldRazielData::PlayerMarkupTuneDataTable` (`+0x4c8`), `TargetingQueryType`, `TargetingType`, `TargetingQuery` (`0x10`), `TargetingMarkupTest` (`0x14`), `TargetingSearch` (`0x0c`); globals `gMarkUpDetector` (`0x01117484`), `gPlayerMovementMarkUpID` (`0x01117488`), `gPlayerWaterMarkUpID` (`0x0111748c`); `cdc::Dist3`, `cdc::CompMin`, `cdc::CompMax`; removed temporary `MarkupManager` shim in `MultibodyClient.cpp`.

### Priority 1 (Batch 5) — WorldRep, Zipline, InverseKinematics, IKCloth & WaterProxy (`src/game/WorldRep/WorldRep.*`, `src/game/Objects/zipline.*`, `src/game/InverseKinematics.*`, `src/game/IKCloth.*`, `src/game/WaterProxy.*`)
Original Modules: `WorldRep.obj` (`7,136 B`, 17 procs; shift `-0x2b20..-0x2b50`), `zipline.obj` (`911 B`, 7 procs; shift `-0x2000`), `InverseKinematics.obj` (`1,702 B`, 6 procs; shift `-0x1680`), `IKCloth.obj` (`183 B`, 1 proc; shift `-0x1600`), `WaterProxy.obj` (`204 B`, 2 procs; shift `-0x1970`)

| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `WaterProxyDisturbPoint`, `WaterProxyDisturbLinear` | `0x0046f2f0..0x0046f3c5` / `0x00470c60..0x00470d35` | [x] Done | `WaterProxy.cpp` |
| `COLLIDE_ClothFollowerInterpDone` | `0x004543c0..0x00454476` / `0x004559c0..0x00455a76` | [x] Done | `IKCloth.cpp` |
| `IKSolver` (`IKSolver`, `~IKSolver`, `SetTargetTrans`, `GetCorrectionQuat`, `SetJoint`, `Solve`) | `0x00459210..0x004598d3` / `0x0045a890..0x0045af53` | [x] Done | `InverseKinematics.cpp` |
| `ZIPLINE_Idle`, `ZIPLINE_Create`, `ZIPLINE_Init`, `ZIPLINE_Process`, `ZIPLINE_Draw`, `ZIPLINE_Query`, `ZIPLINE_ProcessIntroData` | `0x0054e990..0x0054ed39` / `0x00550990..0x00550d39`, `0x0053f500` | [x] Done | `zipline.cpp` |
| `MarkupTargetNarrowPhaseData::ParseClientData`, `PLAYER_GetOrderedMarkupExtents`, `PLAYER_ForgetLastMarkup`, `PrimDetectResult::operator<`, `FindTurn`, `PLAYER_PolyLineGetSegmentDirection`, `playerCalcPolyLinePoint`, `cdc::QSortComparer<PrimDetectResult>::Compare`, `PLAYER_NearestPointOnLine`, `PLAYER_PolyLineGetNearestPointTarget`, `PLAYER_PolyLineGet2NearestPointTargets`, `cdc::Sort<PrimDetectResult>`, `PLAYER_MarkupTargetNarrowPhase`, `PLAYER_MarkupFindIntersections`, `FindConnected`, `PLAYER_MarkupDetectForward` | `0x005d7c20..0x005d983a` / `0x005da770..0x005dc38a` | [x] Done | `WorldRep.cpp` |
- **Structs, Enums & Helpers Added/Updated**: `ClothNode` (`0x30`), `IKSolver::IKJoint` (`0x40`), `IKSolver` (`0x30`), `ObjProp` (`0x08`), `ObjState` (`0x54`), `_WasHitData` (`0x0c`, retail-verified `int16_t` `iLastHitAtom`/`iLastHitHPrim`), `ZipLineProp` (`0x1c`), `ZipLineIntroData` (`0x2c`), `ZipLineData` (`0x80`), `MarkupTargetType`, `MarkupTarget` (`0x30`), `IgnoreMarkupSegments` (`0x1c`), `MarkupTargetNarrowPhaseData` (`0x60`), `PrimDetectType`, `MarkUpInfo` (`0x40`), `PrimDetectResult` (`0x50`), `PrimDetectResults` (`0x330`), `PrimDetectParams` (`0x340`); `MarkupManager::GetSAP()`, `cdc::Vector::Len2`, `cdc::Vector::UnitVec2`, `cdc::Dot2`, `cdc::Sign`, `cdc::Min`, `cdc::Max`, `cdc::operator*(Matrix, Vector3)`.

### Priority 1 (Batch 6) — RopeObj, TrackStream & VehicleMovement (`src/game/Objects/ropeobj.*`, `src/game/VehicleSection/TrackStream.*`, `src/game/VehicleSection/VehicleMovement.*`, `src/game/Save/SaveDataWorkSpace.h`)
Original Modules: `ropeobj.obj` (`4,448 B`, 8 procs; shift `-0x2000`), `TrackStream.obj` (`3,980 B`, 18 procs + 4 static init/atexit; shift `-0x2b20`), `VehicleMovement.obj` (`2,388 B`, 24 procs; shift `-0x2b20`)

| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `ROPEOBJ_Idle`, `ROPEOBJ_Query`, `ROPEOBJ_ProcessIntroData`, `ROPEOBJ_GetAtom`, `ROPEOBJ_Init`, `ROPEOBJ_GetAtomAnchor`, `ROPEOBJ_CreateRope`, `ROPEOBJ_Process` | `0x0053d1c0..0x0053e352` / `0x0053f1c0..0x00540352` | [x] Done | `ropeobj.cpp` |
| `TrackStreamImpl` (`TrackStreamImpl`, `~TrackStreamImpl`, `Init`, `InitStatic`, `Reset`, `GetActiveTrackPoint`, `GetActiveTrackIndex`, `IsPlayerOnTrack`, `IsFinished`, `GetCurrentTrackPoint`, `GetTrackPoint`, `GetActiveTrackEndPoint`, `GetTrackPosition`, `GetNextPiece`, `GetPrevPiece`, `GetTrackPointInDirection`, `GetTrackPointInDirectionWithDist`, `GetClosestPiece`, `AdvanceTrack`, `Update`, `UpdatePlayerOnTrack`, `UpdateStreaming`, `GetActiveTrackLength`, `GetActiveTrackDistRemaining`) & `TrackStream` facade | `0x005d5ba0..0x005d6b5d` / `0x005d86c0..0x005d967d` | [x] Done | `TrackStream.cpp` |
| `VehicleMovementImpl` (`Init`, `Reset`, `SetAutoDrive`, `GetAutoDrive`, `SetPlayerTrackOffset`, `GetPlayerTrackOffset`, `Update`, `UpdateAutoDrive`, `UpdateSpeedControl`, `UpdateSteering`, `GetPlayerDistanceFromTrack`, `GetClosestTrackPoint`, `GetTrackAngle`, `GetTrackDirection`, `GetTrackSpeed`, `IsOnTrack`, `IsFinished`, `GetDistanceRemaining`, `GetTrackLength`, `GetCurrentSpeed`, `GetDesiredSpeed`, `GetVehicleInstance`, `GetVehicle`) & `VehicleMovement` facade | `0x005d6b60..0x005d758b` / `0x005d9680..0x005da0ab` | [x] Done | `VehicleMovement.cpp` |
- **Structs, Enums & Helpers Added/Updated**: `ROPEOBJ_ConnectionType`, `_ObjSaveData` (`0x04`), `RopeObjSaveData` (`0x08`), `RopeObjProp` (`0x48`), `RopeObjIntroData` (`0x74`), `RopeObjData` (`0x78`), `SaveDataWorkSpace` (`0x08`, `gSaveDataWorkSpace` `0x0113f7a0`), `cdc::FixedArray<T, N>` (`FixedArray<int16_t, 16>` `0x24`, `FixedArray<int16_t, 64>` `0x84`), `OldRazielData::Rope.minLength`, `Player::jumpTargetInst`, `cdc::operator-(Vector)`, `cdc::CompAbs`, `cdc::ACos`.

### Priority 1 (Batch 7) — WaterVolume (`src/game/Objects/watervolume.h`, `src/game/Objects/watervolume.cpp`)
Original Module: `f:\tr7\game\Objects\watervolume.cpp` (`watervolume.obj`, `8,493 B`, 10 procs; PDB -> Retail shift: `-0x2000`, zero SecuROM stubs)

| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `WATERVOLUME_InitMarkupBox`, `WATERVOLUME_SetCurrentPositions`, `WATERVOLUME_Query`, `WATERVOLUME_ProcessIntroData`, `WATERVOLUME_GetCurrentAtPosition`, `WATERVOLUME_GetBobAtPosition`, `WATERVOLUME_Idle`, `WATERVOLUME_AddBuoyancyForce`, `WATERVOLUME_Init`, `WATERVOLUME_Process` | `0x0054a170..0x0054c2d2` / `0x0054c170..0x0054e2d2` | [x] Done | `watervolume.cpp` |
- **Structs & Fields Added/Updated**: `WaterVolumeProp` (`0x1c`), `WaterVolumeIntroData` (`0x34`), `_WaterVolumeSaveData` (`0x1c`), `WaterVolumeData` (`0xd0`), `WaterReport` (`0x20`); corrected `int16_t` widths on `BaseInstance::introNum` (`+0x92`) and `Intro::{objectID,intronum,startFrame,endFrame}` in `instance.h`.

### Priority 1 (Batch 8) — Player Jump Targeting (`src/game/player/playerjumptargeting.h`, `src/game/player/playerjumptargeting.cpp`)
Original Module: `f:\tr7\game\player\playerjumptargeting.cpp` (`playerjumptargeting.obj`, `13,903 B`, 29 procs; PDB -> Retail shift: `-0x2910`)

| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `Parabola` (`GetPos`, `GetVel`) & `ValidTarget` (param ctor, copy ctor) | `0x005b47a0..0x005b4a18` / `0x005b70b0..0x005b7328` | [x] Done | `playerjumptargeting.cpp` |
| Jump Validation Helpers (`SolveCubic`, `HeightCheck`, `RotationLimitCheck`, `PrimFacingCheck`, `MultipleOutcomeSuccessCheck`, `NotTooClose`, `LedgeDynoJumpCheck`, `TargetIsInIgnoreList`) | `0x005b4a20..0x005b5051` / `0x005b7330..0x005b7961` | [x] Done | `playerjumptargeting.cpp` |
| Parabolic Geometry & Collision (`ParabolaVsPoint`, `ParabolaVsSegment`, `ParabolaVsPlane`, `ParabolaCollisionProbe`, `ComputeSplineT`, `HorizontalDistanceCheck`, `VerticalDistanceCheck`, `ComputeMultipleOutcomeDist`) | `0x005b5060..0x005b6538` / `0x005b7970..0x005b8e48` | [x] Done | `playerjumptargeting.cpp` |
| Markup Extents, Containment & Main Search (`ComputeMarkupExtents`, `MarkupBoxContainsPoint`, `LineProbeSAPCallback`, `FindValidJumpTarget`) | `0x005b65e0..0x005b7e5b` (`0x0058bf10` ICF) / `0x005b8ef0..0x005ba7cb` | [x] Done | `playerjumptargeting.cpp` |
- **Structs & Helpers Added/Updated**: `Parabola` (`0x30`), `PotentialTarget` (`0x08`), `ValidTarget` (`0x70`), `JumpTargetingInput` (`0x60`); `cdc::Pair<T1, T2>` and `cdc::Array::operator[]` in `Array.h`; `cdc::Vector::IsZero2()` (`0x005dce50`) in `Math.h`.

### Priority 1 (Batch 9) — VehicleObj (`src/game/Objects/vehicleobj.h`, `src/game/Objects/vehicleobj.cpp`)
Original Module: `f:\tr7\game\Objects\vehicleobj.cpp` (`vehicleobj.obj`, `11,704 B`, 18 procs; PDB -> Retail shift: `-0x2000`; 3 SecuROM-wrapped static helpers reconstructed from PDB/callers)

| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| Broadphase & LineProbe Culling (`VEHICLEOBJ_NearBodyCallback`, `VEHICLEOBJ_NearPlayerCallback`, `VEHICLEOBJ_NearEnemyCallback`, `VEHICLEOBJ_LineProbeGeometryCulling`, `VEHICLEOBJ_LineProbeMeshCulling`) | `0x00547320..0x0054757f` / `0x00549320..0x0054957f` | [x] Done | `vehicleobj.cpp` |
| Anim Controllers & Segment Pose (`VEHICLEOBJ_AttachControllers`, `VEHICLEOBJ_DetachControllers`, `VEHICLEOBJ_AnimateControllers`, `VEHICLEOBJ_AnimateSegments`, `VEHICLEOBJ_UpdatePose`) | `0x00547580..0x005478f1`, `0x00548a70..0x005494ef` / `0x00549580..0x005498f1`, `0x0054aa70..0x0054b4ef` | [x] Done | `vehicleobj.cpp` |
| Query, Collision, Messaging & Lifecycle (`VEHICLEOBJ_Query`, `VEHICLEOBJ_Collide`, `VEHICLEOBJ_MessageHandler`, `VEHICLEOBJ_Process`, `VEHICLEOBJ_BuildFork`, `VEHICLEOBJ_SetupPhysics`, `VEHICLEOBJ_Init`, `VEHICLEOBJ_AdditionalCollide`) | `0x00547900..0x00548a6f`, `0x005494f0..0x0054a16f` / `0x00549900..0x0054aa6f`, `0x0054b4f0..0x0054c16f` | [x] Done | `vehicleobj.cpp` |
- **Structs, Enums & Helpers Added/Updated**: `VehicleType`, `VehicleObjState`, `WheelProp` (`0x20`), `EngagementProp` (`0x1c`), `VehicleObjProp` (`0x8c`), `VehicleObjData` (`0x84`), `VehicleSoundReport` (`0x30`); `cdc::Matrix::BuildTranslation` (`0x005de1c0`), `cdc::Matrix::Build(Quat, Vector3)` (`0x005deab0`), `cdc::Euler::Euler(Quat)` (`0x005df1c0`) in `Math.h`; `InterpoBlend::Deactivate` (`0x005619b0`) in `player.h`; `INPUTACTION_{L1,R1,L2,R2,VehicleGas,VehicleBrake}` in `inputsystem.h`; removed duplicate `VehicleType`/`VehicleObjProp` stubs in `player.h` and stale `MultibodySystem` stub in `cameracollide.cpp`.

### Priority 1 (Batch 10) — Forward Dynamics / Hair & Cloth Simulation (`src/game/forwarddynamics.h`, `src/game/forwarddynamics.cpp`)
Original Module: `f:\tr7\game\forwarddynamics.cpp` (`forwarddynamics.obj`, `12,626 B`, 39 procs; PDB -> Retail shift: `-0x1340`, zero SecuROM stubs)

| Function / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| Point Pool & Setup (`CLOTH_ForwardDynamicsAllocatePoints`, `CLOTH_ForwardDynamicsDeallocatePoints`, `CLOTH_SetUpForwardDynamics`, `CLOTH_RelocateForwardDynamics`) | `0x00432580..0x004327cf`, `0x00433890..0x004338e5` / `0x004338c0..0x00433b0f`, `0x00434bd0..0x00434c25` | [x] Done | `forwarddynamics.cpp` |
| Verlet Integration, Constraints & Collisions (`CLOTH_ForwardDynamicsExecuteHandednessRules`, `CLOTH_ForwardDynamicsExecuteCapsuleRules`, `CLOTH_ForwardDynamicsHandleSphereCollision`, `CLOTH_ForwardDynamicsExecuteDistanceRules`, `CLOTH_ForwardDynamicsMovePoints`, `CLOTH_ForwardDynamicsHandleCollisions`, `CLOTH_ForwardDynamicsExecutePlaneRules`, `CLOTH_ForwardDynamicsConstrainPoints`) | `0x004327d0..0x00432cc8`, `0x004332b0..0x00433881`, `0x00434d10..0x004352a5` / `0x00433b10..0x00434008`, `0x004345f0..0x00434bc1`, `0x00436050..0x004365e5` | [x] Done | `forwarddynamics.cpp` |
| Cloth Lifecycle, Wind/Impulses, Relocate/Reorient & Segment Matrix Mapping (`CLOTH_SetupCloth`, `CLOTH_CleanUpCloth`, `CLOTH_ClothGetEulerAnglesFromMatrix`, `CLOTH_ClothApplyMatrixFromEulerAngles`, `CLOTH_ClothAddImpulses`, `CLOTH_ClothAddWind`, `CLOTH_SegmentPivot`, `CLOTH_ConvertMatrixToInterpState`, `CLOTH_TurnOffCloth`, `CLOTH_RelocateAllCloth`, `CLOTH_ReorientAllCloth`, `CLOTH_ClothApplyTransformInOrderUpTo`, `CLOTH_ClothSetPoints`, `CLOTH_InitClothState`, `CLOTH_TurnOnCloth`, `CLOTH_ClothConstrainMatrix`, `CLOTH_ClothJointMapToMatrix`, `CLOTH_ClothSetMatrix`, `CLOTH_ClothUpdateSegment`, `CLOTH_ClothUpdateState`, `CLOTH_RelaxAllCloth`, `CLOTH_ClothUpdateAllSegments`, `CLOTH_UpdateAllCloth`) | `0x00432cd0..0x004332a5`, `0x004338f0..0x00433e96`, `0x00434100..0x00434d01`, `0x004352b0..0x0043577e` / `0x00434010..0x004345e5`, `0x00434c30..0x004351d6`, `0x00435440..0x00436041`, `0x004365f0..0x00436abe` | [x] Done | `forwarddynamics.cpp` |
| Supporting Math & Container Helpers (`cdc::Matrix::RotX(float)`, `cdc::Matrix::RotY(float)`, `cdc::ArrayImpl::insert` / `cdc::ArrayMap<K, V>`) | `0x00432540..0x0043257d`, `0x00433ea0..0x004340f6` / `0x00433880..0x004338bd`, `0x004351e0..0x00435436` | [x] Done | `Math.h` / `Array.h` |
- **Structs & Globals Added**: `FDDistanceRule` (`0x10`), `FDCapsuleRule` (`0x0c`), `FDPlaneRule` (`0x08`), `FDHandednessRule` (`0x08`), `FDCollideRule` (`0x08`), `FDSphereCollideRule` (`0x08`), `FDSideCollideRule` (`0x04`), `FDPointMoveRule` (`0x04`), `Sphere` (`0x20`), `SCollideInfo` (`0x1c`), `ForwardDynamics` (`0xa0`), `ClothPoint` (`0x14`), `ClothJointMap` (`0x28`), `ClothSetup` (`0x4c`), `Cloth` (`0xf0`), `ClothMarkerPlaneData` (`0x20`); `gClothMarkerCache` (`0x0107f5e4`), `gLoadingCloth` (`0x010c0994`); `cdc::ArrayMap<K, V>` (`0x0c`) in `Array.h`.

---

#### Priority 2, Batch 1: Progression, Difficulty, Rewards, Stats, Unlocks, Time Trial & Chronicle (`6,527 B` — 6 `.obj` modules, 45 procs)

| Module / Group | Address (Retail / PDB) | Status | Source File |
|---|---|---|---|
| `GameDifficulty.obj` (`GameDifficultySettings::DifficultyIndex`) | `0x0044f5a0..0x0044f5ba` / `0x00450930` | [x] Done | `GameDifficulty.h/.cpp` |
| `Rewards.obj` (All 17 `Reward_*` functions: Bronze/Silver/Gold collect, level & played getters/totals, `Reward_RefreshAllGameValues`, `Reward_Collect`) | `0x00464a10..0x004651ed` / `0x004663d0..0x00466b10+` | [x] Done | `Rewards.h/.cpp` |
| `stats.obj` (`STATS_PlayedChapterCount`, `STATS_PlayableChapterCount`, `STATS_UpdateCurrentPercentComplete`) | `0x0046ac90..0x0046ae8e` / `0x0046c640..0x0046c6f0+` | [x] Done | `stats.h/.cpp` |
| `TimeTrial.obj` (`TimeTrial_OKDialog`, `TimeTrial_DoFail`) | `0x0046e090..0x0046e1b2` / `0x0046f9f0..0x0046fae0+` | [x] Done | `TimeTrial.h/.cpp` |
| `unlocks.obj` (`UnlockItem::IsUnlocked`, `PercentageUnlocked`, `UnlockItem::GetPercentUnlocked`, `UnlocksTable::GetUnlockedCount`, `IsUnlockedByTextID`, `IsUnlockedByUnlockID`, `GetCatagoryMaxPercentToUnlock`, `SetupLevelCompleteUnlocksText`, `UpdateGameValues`, `RememberUnlockedStatus`) | `0x0046e1c0..0x0046e96b` / `0x0046fb20..0x00470270+` | [x] Done | `unlocks.h/.cpp` |
| `chronicle.obj` (All 12 `CHRONICLE_*` functions: slideshow, inventory loadout, chapter switch/vars/flow/info/check, goal points, dark chronicles) | `0x004207b0..0x00420f86` / `0x0041f7d0..0x0041ffa0+` | [x] Done | `chronicle.h/.cpp` |
- **Structs & Retail Layout Fixes**:
  - Updated `GlobalInfo` (`src/game/globalinfo.h`): moved 8-byte retail padding from `+0x5c` to `+0x04` (`retailPad04[8]` after `serializationInfo`), aligning retail offsets for `playerObjects` (`+0x0c`), `menuItems` (`+0x10`), `chapterCount` (`+0x1c`), `chapterList` (`+0x20`), `unlockableTable` (`+0x4c`), `cameraDefaults` (`+0x64`), `percentCompleteRatio` (`+0x84`), and `markupTuneData` (`+0x94`).
  - Added `GameTracker::currentDarkChronicle` (`+0x4a0`) and `GameTracker::playTime` (`+0x4b0`) to `src/game/main.h` with `static_assert`s.
  - Added PDB-verified structs & headers (`SaveInfo.h`, `GameValue.h`, `Rewards.h`, `GameDifficulty.h`, `unlocks.h`): `GameDifficultySettings` (`0x48`), `GameDifficulty` (`0x18`), `CheckPoint` (`0x18`), `LevelDialogueSaveData` (`0x118`), `PlayerInventory` (`0x0c`), `ChapterSpec` (`0x68`), `DarkChronicle` (`0x20`), `MenuItems` (`0x240`), `SaveGameHeader` (`0x60`), `PlayerSaveData` (`0x44`), `ChapterSaveData` (`0x18`), `SaveGameFlow` (`0x130`), `GlobalSaveTracker` (`0x818`), `RewardIntroData` (`0x1c`), `UnlockItem` (`0x10`), `UnlocksTable` (`0x18`), `GameValueType`, `GameTextIDType`, `RewardType`, `GameUnlockID`, `UnlockCatagory`.
  - Documented SecuROM 13-byte/6-byte prologue hooks at `Reward_GetLevelBronzeCollected` (`0x00464bb4`) and `UnlockItem::IsUnlocked` (`0x0046e1c0`).

#### Priority 2, Batch 2: Tier B Pickups & Checkpoints (`instantpickup`, `collectibles` — 10 functions, `3,298 B`, Verified vs Retail + PDB)
| Function / Module | Retail VA / PDB VA | Status | Implementation |
|---|---|---|---|
| `instantpickup.obj` (`INSTANTPICKUP_Query`, `INSTANTPICKUP_MessageHandler`, `INSTANTPICKUP_Process`, `INSTANTPICKUP_Init`) | `0x0052ec10..0x0052ef2f` / `0x005308f0..0x00530b20+` | [x] Done | `Objects/instantpickup.h/.cpp` |
| `collectibles.obj` (`COLLECTIBLE_Process`, `COLLECTIBLE_Query`, `CHECKPOINT_SetMusicAndWeather`, `CHECKPOINT_HandlePlayer`, `COLLECTIBLE_Idle`, `COLLECTIBLE_Init`) | `0x0052aae0..0x0052b501` / `0x0052c790..0x0052d010+` | [x] Done | `Objects/collectibles.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Added `InstantPickupProp` (`0x10`), `InstantPickupData` (`0x58`), `COLLECTIBLEType` (`0..12`), `_CollectibleProp` (`0x18`), `_CollectibleSaveData` (`0x10`), `_CollectibleData` (`0x5c`), and `CheckPointIntroData` (`0x28`) with `static_assert` size & offset checks.
  - Exposed `GameTracker::playingDarkChronicleCinematic` (`+0x49c`) in `src/game/main.h` (`static_assert(sizeof(GameTracker) == 0x4b8)`).
  - Verified all indexed switch tables in `INSTANTPICKUP_Query` (`0x49..0x4b, 0x55`) and `COLLECTIBLE_Query` (`0x0d, 0x17, 0x1b, 0x2b, 0x52, 0x55, 0x58, 0xb2, 0xb3, 0xc9, 0x12c`), retail `0 << val` `iflags3` quirk on `0x800150`/`0x800151`, and `maxCheckeeDistance` fallback (`2048.0f`).
  - Documented SecuROM VM jump stubs on `CHECKPOINT_SetMusicAndWeather` (`0x0052ae20`, `ds:0x1bf5b2c`) and `CHECKPOINT_HandlePlayer` (`0x0052ae60`, `ds:0x1bf5d00`).

#### Priority 2, Batch 3: Tier C Breakables Base & Fire (`breakable`, `flammable` — 24 functions, `6,605 B`, Verified vs Retail + PDB)
| Function / Module | Retail VA / PDB VA | Status | Implementation |
|---|---|---|---|
| `breakable.obj` (`BREAKABLE_SetupCollisionForIdleState`, `BREAKABLE_SetupCollisionForThrownState`, `BREAKABLE_SetupCollisionForBreakingState`, `BREAKABLE_IsVulnerable`, `BREAKABLE_HitMeOneTime`, `BREAKABLE_MessageHandler`, `BREAKABLE_Query`, `BREAKABLE_Heal`, `BREAKABLE_ApplySplashDamage`) | `0x005214c0..0x00522011` / `0x005230b0..0x00523c02` | [x] Done | `Objects/breakable.h/.cpp` |
| `flammable.obj` (`Flammable::FLAMMABLE_BurnForTime`, `Flammable::FLAMMABLE_CheckBurnBreak`, `FLAMMABLE_IsPendingBurn`, `FLAMMABLE_IsBurning`, `FLAMMABLE_StartBurning`, `FLAMMABLE_BurnTransition`, `FLAMMABLE_Burnout`, `FLAMMABLE_Snuff`, `FLAMMABLE_Douse`, `FLAMMABLE_StateTransition`, `FLAMMABLE_Process`, `FLAMMABLE_Query`, `FLAMMABLE_MessageHandler`, `FLAMMABLE_Init`, `FLAMMABLE_ProcessIntroData`) | `0x0052bf50..0x0052ce7f` / `0x0052dc00..0x0052eb30` | [x] Done | `Objects/flammable.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Added `DamageType` (`0..13`), `BreakableHitResult` (`0..5`), `BreakableProp` (`0x2c`), `BreakableData` (`0x74`), `eFlammableState` (`0..9`), `eFlammableEvent` (`0..10`), `FlammableSaveState` (`0..3`), `FlammableSaveData` (`0x08`), `FlammableIntroData` (`0x1c`), and `Flammable` (`0x84`) with `static_assert` size & offset checks.
  - Verified all switch jump tables in `BREAKABLE_Query`, `FLAMMABLE_Query`, `FLAMMABLE_StateTransition`, `FLAMMABLE_Process`, `FLAMMABLE_MessageHandler`, and `FLAMMABLE_ProcessIntroData`, plus splash damage/impulse dispatch (`SetMonsterHitData` / `SetCollideForceData` / `MULTIBODY_Explosion`).
  - Documented SecuROM stubs on `BREAKABLE_SetupCollisionForIdleState` (`0x005214c0`), `BREAKABLE_SetupCollisionForThrownState` (`0x005214e0`), `BREAKABLE_IsVulnerable` (`0x00521520`), `BREAKABLE_MessageHandler` (`0x00521660`), `FLAMMABLE_IsPendingBurn` (`0x0052bfe0`), `FLAMMABLE_IsBurning` (`0x0052c000`), and `FLAMMABLE_StartBurning`/`FLAMMABLE_BurnTransition` prologues (`0x0052c030`, `0x0052c080`).

#### Priority 2, Batch 4: Tier C Incidental & Static Breakables (`breakableincidental`, `breakablestatic` — 29 functions, `9,540 B`, Verified vs Retail + PDB)
| Function / Module | Retail VA / PDB VA | Status | Implementation |
|---|---|---|---|
| `breakableincidental.obj` (`BREAKABLEINCIDENTAL_Break`, `Process`, `SetSpeedAndGravityFromTarget`, `Throw`, `AttemptToInflictDamage`, `Query`, `Collide`, `LookForTarget`, `SetVelAndPosForThrow`, `MakeThrowTargetPos`, `PrepLaunchBObjChooseTarget`, `InstanceSetPosRotWithRotationPivot`, `ProceduralTKAcquireAnimation`, `MessageHandler`, `Init`) | `0x00522020..0x005233ef` / `0x00523c10..0x00524fe0` | [x] Done | `Objects/breakableincidental.h/.cpp` |
| `breakablestatic.obj` (`BREAKABLESTATIC_PickCurrentDamageState`, `UpdateDamageState`, `IsActivated`, `Process`, `Query`, `Collide`, `Break`, `AttemptToInflictDamage`, `CommonUninit`, `ProcessIntroData`, `ProceduralTKAcquireAnimation`, `MessageHandler`, `CommonInit`, `Init`) | `0x005233f0..0x0052463f` / `0x00524fe0..0x00526227` | [x] Done | `Objects/breakablestatic.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Added `BreakableIncidentalState` (`0..6`), `BreakableIncidentalProp` (`0x48`), `BreakableIncidentalData` (`0x100`), `BreakableStaticState` (`0..7`), `BreakableStaticSaveDataState` (`0..2`), `BreakableStaticDamageState` (`0x08`), `BreakableStaticSaveData` (`0x08`), `BreakableStaticProp` (`0x48`), `BreakableStaticData` (`0xa0`), and `BreakableStaticIntroData` (`0x20`) with `static_assert` size & offset checks.
  - Verified all switch jump tables in `BREAKABLEINCIDENTAL_Query` (`0x2b, 0x2d, 0x67, 0x6a, 0xb1, 0xbf, 0x139..0x13d`) and `BREAKABLESTATIC_Query` (`0x17, 0x2b, 0x52, 0x6a, 0xb1, 0xb4, 0xb5, 0xbf, 0x139..0x13d`), `"collectableholder"` filter & save state reload (`0x100007`), `elementType == 666` thrown-breakable impact forwarding, and retail `0 << bit` `iflags2` quirk on `0x800150`/`0x800151`.
  - Documented SecuROM stubs on `BREAKABLEINCIDENTAL_PrepLaunchBObjChooseTarget` (`0x00522b00`, `ds:0x1bf5ae4`), `BREAKABLEINCIDENTAL_InstanceSetPosRotWithRotationPivot` prologue (`0x00522b46`, `ds:0x1bf5794`), `BREAKABLESTATIC_Process` (`0x00523590`, `ds:0x1bf5b30`), and `BREAKABLESTATIC_AttemptToInflictDamage` prologue (`0x00523a90`, `ds:0x1bf5e20`).

#### Priority 2, Batch 5 (`rigidbodybreakable.obj` — `8,941 B`, 18 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `rigidbodybreakable.obj` (`RIGIDBODYBREAKABLE_WeldJointDestroyed`, `CreateAtoms`, `DestroyAtoms`, `BrokenExtras`, `Shatter`, `Break`, `EvaluateConditions` x2, `SaveAll`, `RestoreAll`, `CreateUnbrokenRigidBody`, `Explode`, `ReallyBreak`, `Process`, `CheckForCollisionBreak`, `Idle`, `Init`, `Query`) | `0x00534f50..0x0053722f` / `0x00536c00..0x00538f4b` | [x] Done | `Objects/rigidbodybreakable.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Added `AtomBreakState` (`0x0c`), `BreakConditionFlags` & `BreakCondition` (`0x14`), `AtomProp` (`0x1c`), `AtomState` (`0x0c`), `AtomGroup` (`0x1c4`), `BreakResultType`, `BreakResultFlags`, `UnbrokenBreakResult` (`0x3c`), `BreakTransition` (`0x18`), `ManualKnockback` (`0x08`), `RigidBodyBreakableProp` (`0x28`), `RigidBodyBreakableDataFlags`, `RigidBodyBreakableData` (`0x280`), `RBAtomSaveData` (`0x20`), `RBBreakableSaveGuts` (`0x34`), and global `whichAtomToFollow` (`0x00f17154`) with `static_assert` size & offset checks.
  - Verified all switch jump tables in `RIGIDBODYBREAKABLE_Idle` (`0x4000a, 0x4000b, 0x40013, 0x40084, 0x400a0, 0x400a2, 0x400a3, 0x100007, 0x100008, 0x800021, 0x800022, 0x80004f, 0x800080, 0x800083, 0x800088, 0x800089, 0x8000b0..0x8000b2, 0x800150..0x800152, 0x800160, 0x800170, 0x800300, 0x800301, 0x1000000`) and `RIGIDBODYBREAKABLE_Query` (`0x01, 0x17, 0x1d, 0x52, 0xbf, 0xcc, 0xcf, 0xd1, 0xd2, 0xeb..0xee, 0x130, 0x131, 0x13e, 0x145`), `m_fakeIntroPos` save/restore delta encoding, `WeldToGround` joint setup & destruction callback, `CheckForCollisionBreak` (`25.0f` threshold), and `Explode` marker lookup & multibody explosion dispatch.
  - Documented SecuROM stubs on `CreateAtoms`, `DestroyAtoms`, `BrokenExtras`, `Shatter`, `Break`, and both `EvaluateConditions` overloads (`0x00534f80..0x0053534f`).

#### Priority 2, Batch 6 (`projectiles.obj` — `2,272 B`, 7 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `projectiles.obj` (`PROJECTILE_Process`, `Query`, `Fly`, `GetObliqueDirection`, `Idle`, `Init`, `Collide`) | `0x00533f10..0x0053480f` / `0x00535bc0..0x005364bf` | [x] Done | `Objects/projectiles.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Added `_ObjWeaponAttributes` (`0xa8`), `__Projectile` (`0x2c`), `__ProjectileProp` (`0x10`), `_ThrowData` (`0x30`), `_GravitateData` (`0x40`), `_ProjectileData` (`0xe0`), and `evObjectThrowData` (`0x80`) with `static_assert` size & offset checks (verifying `int16_t` `throwangle`..`knockbackDist` and `uint8_t` `knockbackFrames`/`hitFXID` fields in `__Projectile` directly from `movsx`/`movzx` instructions).
  - Decoded `PROJECTILE_Query` jump table (`0x04, 0x2e, 0x30, 0x31, 0x33, 0x3b, 0x64` — noting `0x3b` returns the precomputed `__Projectile*` entry), `PROJECTILE_GetObliqueDirection` axis snapping (`0.5f` oblique ratio / `4096.0f` vector), and `PROJECTILE_Collide` `SetMonsterHitData` + `SetCollideForceData` dispatch & terrain vs object/breakable filtering.

#### Priority 2, Batch 7 (`chuckable.obj` — `25,514 B`, 55 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `chuckable.obj` (`CHUCKABLE_AnimCallback`, `Collide`, `KillChuckableObject`, `CheckNearbyInstances`, `PrepFadeOut`, `DoFadeout`, `ApplyWaveBlastDamageToInstance`, `UpdateWaveBlastWorldMarkers`, `CheckBlastWaveIntersectionWithTerrain`, `TriggerEffects`, `BirthChuckable`, `CreateProjectile`, `TrackTarget`, `LeadTarget`, `DoTrackTarget`, `RBTrackTarget`, `SetupLineUp`, `Reflect`, `GetLaunchVel`, `FireProjectile`, `CheckAttachedMovement`, `ApplyWaveBlastDamage`, `Blast`, `DoSplashDamage`, `GetVelocity`, `Retract`, `Detonate`, `Query`, `AdditionalCollide`, `ReleaseGrapple`, `Default`, `Idle`, `Fizzle`, `Grappled`, `DoFizzle`, `Land`, `DoLand`, `HandleCollision`, `Fall`, `HitDone`, `Hit`, `HandleRBCollision`, `Fly`, `LaunchProjectile`, `Throw`, `InFlight`, `HandleOrientation`, `DoFlight`, `Held`, `Init`, `Process`) | `0x00524640..0x0052aaff` / `0x00526290..0x0052c781` | [x] Done | `Objects/chuckable.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Added `BlastWaveData` (`0xf0`), `_ChuckableObject` (`0x98`), `__ChuckableProp` (`0xa4`), and `_ChuckableData` (`0x1b0`) with `static_assert` size & offset checks (verifying exact `int16_t` `groundAngle`..`travelTime`, `upperLineOffset`..`heightAboveGround`, `damageCylinder*`, `waveBlastHeight`..`idleOnGroundTargetVelOffsetDist`, and `uint8_t` anim/grab fields directly from retail `trl.exe` `movsx`/`movzx`/`word`/`byte` accesses).
  - Decoded `CHUCKABLE_Query` jump table (`0x04, 0x64, 0xd6, 0xd7, 0xda, 0xea`), `CHUCKABLE_HandleCollision` jump table (`0..5`), full state machine transitions (`Held`, `Throw`, `Fly`, `Blast`, `Hit`, `Fall`, `Land`, `Idle`, `Fizzle`, `Grappled`, `Retract`, `Detonate`), blast-wave `0x2a0`-byte `BlastWaveData` allocation & dynamic marker tracking, rigid-body & non-RB tracking/orientation paths, and grapple/melee attach logic.
  - Documented SecuROM-wrapped entry stubs (`KillChuckableObject`, `DoFadeout`, `UpdateWaveBlastWorldMarkers`, `TriggerEffects`, `Reflect`, `GetVelocity`, `ReleaseGrapple`, `Default`, `DoLand`, `HandleRBCollision`, `LaunchProjectile`, `InFlight`, `DoFlight`) from their visible shadows, callers, and PDB signatures.

#### Priority 2, Batch 8 (`weapons.obj` + `rigidbodyweapon.obj` — `13,939 B`, 24 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `weapons.obj` (`WEAPON_Collide`, `PreLaunchProjectile`, `Reload`, `RequestReload`, `GetTotalAmmo`, `SetContactCollision`, `Query`, `AddJitter`, `FireProjectile`, `LaunchProjectile`, `Process`, `TraceFire`, `FireSingle`, `Default`, `Fall`, `Idle`, `Owned`, `Init`) | `0x0054c2e0..0x0054e986` / `0x0054e2e0..0x00550987` | [x] Done | `Objects/weapons.h/.cpp` |
| `rigidbodyweapon.obj` (`RBWEAPON_GetIdleAnim`, `Default`, `Idle`, `Owned`, `Init`, `Process`) | `0x0053c1f0..0x0053d1b4` / `0x0053e150..0x0053f1b5` | [x] Done | `Objects/rigidbodyweapon.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Added `EInvItem`, `WeaponFlag`, `_RealignData` (`0x50`), `_InvItemProp` (`0x70`), `_WeaponProp` (`0x124`), `RBWeaponProp` (`0x128`), `_WeaponData` (`0x140`), `SingleFireDataBlock` (`0x40`), `STraceFireData` (`0x70`), and `evMonsterFireProjectileData` (`0x28`) with `static_assert` size & offset checks (verifying 1-byte `uProjectileAttach`/`uProjectileAttach2` & `uAmmoClip` widths from retail `movsbl`/`movzbl`/`mov byte ptr` accesses where DTP PDB listed `short`).
  - Verified float constants (`PI`, `PI/180`, `2*PI/32768`, `-30.0f`, `2048.0f`), decoded both `WEAPON_Query` jump tables (`0x02..0x33`, `0x34..0x12c`) and both `RBWEAPON_Default` jump tables (`0x40003..0x40017`, `0x800083..0x800152`), factored shared `WEAPON_HandleCommonDefaultMessage` / `WEAPON_InitCommonData` / `WEAPON_PlayAnimIfNeeded` helpers without duplication, and documented SecuROM-wrapped `WEAPON_RequestReload`, `WEAPON_GetTotalAmmo`, and `WEAPON_Default` alongside the retail `+0x140` `bKeepBodyOnSleep` tail byte in `RBWeaponRuntimeData`.

#### Priority 2, Batch 9 (`gear.obj` — `7,472 B`, 14 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `gear.obj` (`GEAR_Query`, `Process`, `ThrowProjectile`, `StickyBombProcess`, `BinocularsProcess`, `LaunchProjectile`, `Default`, `Idle`, `BinocularsMessage`, `FlareMessage`, `HealthPackMessage`, `GrappleMessage`, `StickyBombMessage`, `Init`) | `0x0052ce80..0x0052ec01` / `0x0052eb30..0x005308e1` | [x] Done | `Objects/gear.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Added `_GearFunctions` (`0x10`), `_GearProp` (`0x90`), and `_GearData` (`0x78`) with `static_assert` size & offset checks, verifying 16-bit retail accesses on `_GearProp::quantityMax`, `quantityPickup`, `iToggleDrainTime`, and `iToggleChargeTime`.
  - Dumped `GEAR_FUNC[7]` (`0x00f17030`) directly from `trl.exe` (`""`, `"Binoculars"`, `"Flare"`, `"Healthpack"`, `"Grappling Gun"`, `"Sticky Bomb"`, `"Electronic Tool"`), decoded all 3 jump tables (`GEAR_Query` `0x2f..0x12b`, `GEAR_Default` JT1 `0x800008..0x800083` & JT2 `0x8000b0..0x800124`), verified camera ray-probe (`theCamera.core.Rotation`, `theCamera.targetPos`) & `SetObjectChuckableThrowData` / `CHUCKABLE_FireProjectile` launch args, and documented SecuROM-wrapped `GEAR_ThrowProjectile` (`0x0052d2a0`).

#### Priority 2, Batch 10 (`turret.obj` — `14,233 B`, 36 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `turret.obj` (`TURRET_UpdateTurnAnimTimer`, `GetUser`, `MannedByPlayer`, `ReadyToFire`, `MagGunKillMotors`, `AttractEnd`, `Query`, `TurnByAmount`, `TargetPosInRange`, `TargetInRange`, `SetUser`, `GetBestTarget`, `GetPosForUser`, `MagGunJointDestroyCallback`, `MagGunAttractUpdatePhysics`, `Turn`, `Aim`, `UpdateUser`, `MagGunCreateMotors`, `MagGunRepelPhysics`, `MagGunRepel`, `Fire`, `SetState`, `AIFiringStateProcess`, `MagGunAttractUpdate`, `FireStart`, `FireEnd`, `AttractStart`, `Enable`, `ProcessStates`, `Process`, `MessageHandler`, `Init`, `ProcessIntroData`) | `0x00543a70..0x00547313` / `0x00545a70..0x00549313` | [x] Done | `Objects/turret.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Added `SenseTarget` (`0x14`), `SRepelTarget` (`0x08`), `TurretProp` (`0x144`), and `TurretData` (`0x160`) with `static_assert` size & offset checks in `Objects/turret.h`, and deduplicated `camera/cameralook.h` to include `Objects/turret.h` (reusing canonical `EngagementProp` from `Objects/vehicleobj.h`).
  - Verified exact retail shift `-0x2000`, decoded all 3 jump tables (`TURRET_Query` `0x0b..0x154`, `TURRET_SetState` `0..6`, `TURRET_ProcessStates` `0..6`), implemented raycast/hit/projectile/antigrav magnetic-cannon physics (`Joint::SetPointMotor`, `SetCollideConnected`, `EnableMotor`, `SetMotor`, `SetMotorMaxForce`, `MULTIBODY_ApplyExternalForces`, `MULTIBODY_LegacyLineProbe`), `MATH3D_AngleMoveTowardf` turning, and documented SecuROM-wrapped `TURRET_MannedByPlayer` (`0x00543b10`).

#### Priority 4, Batch 1 (`ResolveSection`, `GenericSection`, `DTPDataSection`, `ShaderLibSection`, `Resolve` — `7,154 B`, 69 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `ResolveSection.obj` (`EmptySection::StartResource`, `ReleaseResource`, `HandleResourceData`, `HandleResourceEnd`, `HandleResourceCancel`, `GetBasePointer`, `GetSize`, `GetRefCount`, `FindResourceA`, `ResolveSection::Init`) | `0x005bab20..0x005bac89` / `0x005bd490..0x005bd5fa` | [x] Done | `resolve/resolvesection.h/.cpp` |
| `GenericSection.obj` (`GenericSection::StartResource`, `ReleaseResource`, `HandleResourceData`, `HandleResourceEnd`, `HandleResourceCancel`, `GetBasePointer`, `GetSize`, `FindResourceA`) | `0x005b9a70..0x005b9add` / `0x005bc3e0..0x005bc44b` | [x] Done | `resolve/genericsection.h/.cpp` |
| `DTPDataSection.obj` (`DTPDataSection::DTPDataSection`, `~DTPDataSection`, `StartResource`, `ReleaseResource`, `HandleResourceData`, `HandleResourceEnd`, `HandleResourceReady`, `HandleResourceCancel`, `GetSize`, `GetBasePointer`, `GetPointer`, `GetRefCount`, `FindResourceA`) | `0x005b9860..0x005b9a6d` / `0x005bc1d0..0x005bc3e0` | [x] Done | `resolve/dtpdatasection.h/.cpp` |
| `ShaderLibSection.obj` (`ShaderLibSection::StartResource`, `ReleaseResource`, `HandleResourceData`, `HandleResourceEnd`, `HandleResourceCancel`, `GetBasePointer`, `GetSize`, `GetRefCount`, `FindResourceA`, `ShaderLibDB` hash map) | `0x005bacc0..0x005bb58f` / `0x005bd600..0x005bdf03` | [x] Done | `resolve/shaderlibsection.h/.cpp` |
| `Resolve.obj` (`ResolveObject`, `ResolveReceiver::ReceiveData`, `ReceiveStarted`, `ReceiveDone`, `ReceiveCancelled`, `~ResolveReceiver`, `SectionRecord::Release`, `Resolve::Load`, `Release`, `Cancel`, `InMemory`, `IsLoaded`, `ChangeSpecialisation`) | `0x005b9ae0..0x005bab1f` / `0x005bc450..0x005bd490` | [x] Done | `resolve/resolve.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Extended `cdc/cdcFile/FileSystem.h` with `cdc::FileRequest` (`0x04`) and `cdc::FileReceiver` (`0x04`), and completed `SectionInfo` (`0x14`), `DTPData` (`0x10` header), `ShaderDBEntry` (`0x10`), `Relocation` (`0x08`), `SectionResolveList`, `SectionRecordEntry` (`0x08`), `SectionRecord` (`0x08`), `ResolveObject` (`0x18`), and `ResolveReceiver` (`0x44`) with `static_assert` checks.
  - Verified exact retail shift `-0x2970`, decoded `ResolveReceiver::ReceiveData` state machine (`0..6`) & `Relocation` patch switch (`0..3`), `ShaderLibDB` 28-prime resize table (`53..4294967291`), `DTPDataSection::s_dtpData[0x8000]` ID range guard (`"Out of range DTPData ID!"`), and `ResolveSection::s_pSection[10]` initialization order.

#### Priority 4, Batch 2 (`Specialisation`, `demo`, `reloc`, `Spline`, `RelocateWorld`, `ComponentStream` — `13,388 B`, 65 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `Specialisation.obj` (`Specialisation::ContinueChange`, `BlockingChange`) | `0x00467ca0..0x00467d4e` / `0x00469660..0x0046970f` | [x] Done | `specialisation.h/.cpp` |
| `demo.obj` (`DEMO_Load`, `DEMO_Save`, `DEMO_Init`) | `0x00426a00..0x00426afe` / `0x004277b0..0x004278af` (`DEMO_Save` ICF at `0x0061c550`) | [x] Done | `demo.h/.cpp` |
| `reloc.obj` (`GetRelativeAddress`, `RelocatePage`, `InvalidImport`, `ResolveImports`, `MakePeHandle`, `RelocPE`, `GetProcAddress`, `RELOC_Relocate`, `RELOC_FixupAfterLoad`, `RELOC_ExtractLevelNum`, `RELOC_LoadLibrary`, `RELOC_FreeLibrary`, `RELOC_GetEntry`, `RELOC_GetCallTrigger`, `RELOC_GetIsTriggerActive`, `RELOC_ClearLibraryData`) | `0x00463b60..0x004643cd` / `0x00465520..0x00465d8d` | [x] Done | `reloc.h/.cpp` |
| `Spline.obj` (`Spline::GetPoint` x2, `GetVelocity` x2, `GetAcceleration`, `FindTargetGlobal`, `FindTargetLocal`, `FindKey`, `SetFrameNumber`, `Step`; `RSpline::GetQuaternion` x2; `SplineSetFrameNumber<Spline/RSpline>`, `SplineStep<Spline/RSpline>`; `MultiSpline::GetNumFrames`, `GetFrameNumber`, `AtBegin`, `AtEnd`, `Step`, `SetFrameNumber`, `FindTargetGlobal`, `FindTargetLocal`) | `0x00467d50..0x00469347` / `0x00469710..0x0046ad07` | [x] Done | `spline.h/.cpp` |
| `RelocateWorld.obj` (`STREAM_RelocateAttackWaveMovePosLimits`, `RelocateCameras`, `RelocateVMObjects`, `RelocateSFXMarkers`, `STREAM_RelocateMisc`, `RelocateSavedCameras`, `STREAM_AdjustSpline`, `STREAM_OffsetInstancePosition`, `STREAM_SetInstancePosition`, `RelocateStreamPortals`, `RelocateMarkUps`, `RelocateTerrain`, `STREAM_RelocateUnit`) | `0x005d31c0..0x005d3bb1` / `0x005d5c80..0x005d6672` | [x] Done | `Stream/relocateworld.h/.cpp` |
| `ComponentStream.obj` (`STREAM_LoadComponentLevelReturn`, `STREAM_LoadDisconnectedComponent`, `STREAM_ConnectComponentLevel`, `STREAM_ComponentLoadAndInit`, `STREAM_LoadComponentLevel`) | `0x005d2610..0x005d31b7` / `0x005d50d0..0x005d5c78` | [x] Done | `Stream/componentstream.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Verified exact retail shifts: `-0x19c0` (`Specialisation`, `reloc`, `Spline`), `-0xdb0` (`demo` with COMDAT-folded `DEMO_Save`), and `-0x2ac0` (`RelocateWorld`, `ComponentStream`).
  - Added `static_assert`-verified structs `_ControllerRecord` (`0x14`), `_RecordedDemo` (`0x40`), `PEDIRECTORYENTRY` (`0x08`), `PEHEADER` (`0xc8`), `PESECTIONHEADER` (`0x28`), `PEHANDLE` (`0x10`), `PERELOCHEADER` (`0x08`), `PEIMPORTDESCRIPTOR` (`0x14`), `PEEXPORTDIRECTORY` (`0x28`), `VMObject` (`0x70`), `SFXMkr` (`0x104`), `RelocBGInstance` (`0xf0`), and `ComponentLoadData` (`0x114`), reusing existing `Spline`/`RSpline`/`MultiSpline`, `TerrainGroup`, `MarkUp`/`PolyLine`, `StreamUnitPortal`, `Terrain`, `Intro`, and `Camera`.
  - Decoded Hermite & cubic-Bezier (`flags & 8`) polynomial evaluation/derivatives and Newton-Raphson `FindTargetLocal` (16-iter clamp `[-10, 10]`, `0.001f` orthogonal exit, `1000.0f` global fallback) in `Spline.obj`, PE relocation blocks (`ABSOLUTE`, `LOW`, `HIGHLOW`, `HIGHADJ`, `MIPS_JMPADDR`) and `"EventMain"`/`"EventRelocate"`/`"CallTrigger"`/`"IsTriggerActive"` exports in `reloc.obj`, `AttackWaveList` half-word-aligned `AttackWaveRuntime*` table offset and `SavedCinematic[3]` relocation in `RelocateWorld.obj`, and `"comp_entry1"`/`"comp_exit1"` portal rewiring + `"vehone17"`/`"vehoneend1"`/`"vtrainstart1"`/`"vtrainend1"` terrain-group masking in `ComponentStream.obj`.

#### Priority 4, Batch 3 (`GameValue`, `SaveInfo` — `15,573 B`, 106 procs — **Tier A 100% Complete**)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `GameValue.obj` (`GVApply*` x20, `SetGameValue`, `GetGameValue`, `SetGameTextID`, `GetGameTextID`, `StartTimeTrialTimerGameValue`, `SaveOptions`, `RevertOptions`, `HaveOptionsChanged`, `HasOptionChanged`, `SetCompletedGameValues`, `UpdateChapterSaveGameValues`, `SetCostumeValueFromChapter`, `GVApplyPlayerCostume`, 9 ICF `GVApplyNone` aliases) | `0x004521b0..0x0045307f` / `0x00453710..0x0045464c` (`GVApplyNone` ICF at `0x004dee60`) | [x] Done | `GameValue.h/.cpp` |
| `SaveInfo.obj` (`SaveDataWorkSpace::GetStorage`, `SAVE_GetBuffer`, `SAVE_GetCurrentChapter`, `SAVE_ClearMemory`, `SAVE_Init`, `SAVE_UpdateSavedIntro`, `SAVE_UpdateSavedIntroWithIntro`, `SAVE_BufferIntro`, `SAVE_IntroduceBufferIntros`, `SAVE_IntroForStreamID`, `SAVE_HasSavedIntro`, `SAVE_HasSavedLevel`, `SAVE_DeleteBlock`, `SAVE_DeleteInstance`, `SAVE_SetDeadDeadBit`, `SAVE_IsUniqueIDDeadDead`, `SAVE_IsIntroDeadDead`, `SAVE_DoInstanceDeadDead`, `SAVE_MarkDeadDead`, `SAVE_UndestroyInstance`, `SAVE_GetSavedSmallIntro`, `SAVE_GetIntroSpline`, `SAVE_SetLevelStartPlayTime`, `SAVE_UpdatePlayTime`, `SAVE_SaveCheckpointReplayGameRewards`, `SAVE_DebugSaveGame`, `SAVE_LoadSaveGame`, `SAVE_SizeOfFreeSpace`, `SAVE_StartTimeTrial`, `SAVE_SetCurrentChapterPercentComplete`, `SAVE_IsCurrentChapterCompleted`, `SAVE_WasChapterCompleted`, `SAVE_WasChapterTimeTrialCompleted`, `SAVE_WereAllTimeTrialsCompleted`, `SAVE_WasChapterCompletedOnHard`, `SAVE_WasGameCompleted`, `SAVE_WasMansionPuzzleCompleted`, `SAVE_RememberPickedUpReward`, `SAVE_RekillPickedUpRewards`, `SAVE_ClearInstancesAndUnits`, `SAVE_ClearChapterForReplay`, `SAVE_GetSaveFlow`, `SAVE_PurgeAMemoryBlock`, `SAVE_SaveableInstance`, `SAVE_UpdateLevelWithSave`, `SAVE_UpdateGlobalSaveTracker`, `SAVE_RestoreFlowInfo`, `SAVE_RestoreGlobalSaveTracker`, `SAVE_RestoreGame`, `AdvanceDialogue`, `SAVE_RememberDialogue`, `SAVE_ForgetDialogues`, `SAVE_GetDialogueText`, `SAVE_GetDialogueCount`, `SAVE_GetSavedBlock`, `SAVE_CreatedSavedLevel`, `SAVE_Instance`, `SAVE_SaveEverythingInMemory`, `SAVE_SaveGame`, `SAVE_UpdateChapterCompleted`, `SAVE_UpdateGameCompleted`) | `0x005bd940..0x005c0942` / `0x005c00b0..0x005c30d2` | [x] Done | `Save/SaveInfo.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Verified exact retail shifts: `-0x1560` (`GameValue.obj`), `-0x2770` (`SaveInfo.obj`), and ICF aliases (`GVApplyNone` at `0x004dee60`, `SAVE_DebugSaveGame` at `0x0046db80`).
  - Extracted the full 295-entry `GameValueTable` (`0x00f14710`) defaults and setter callbacks, verified `PlayerObjects` (`0x48` B) uses 16-bit costume object IDs across slots `+0x02..+0x46` (`SetCostumeValueFromChapter` + `GVApplyPlayerCostume` cases `100..134`), and confirmed float-sign inversion rules (`invertCameraX`/`AimX` `< 0.0f`, `invertCameraY`/`AimY` `> 0.0f`) and `RevertOptions` pre-assignment before `GVApplyVibration`.
  - Added `static_assert`-verified `SaveInfo` (`0x18000` B), `SavedInfoTracker` (`0x10` B), `SavedIntroWithIntro` (`0x10` B), `SavedIntroSmall` (`0x08` B), `SavedIntroSpline` (`0x10` B), and `SavedLevel` (`0x0c` B); fixed `SavedBasic` (`savedID:4; shiftedSaveSize:12;`) and `SavedIntro` 16-bit aligned IDs in `instance.h`; fixed `TimeTrial_Restart` in `TimeTrial.cpp` to call `SAVE_ClearChapterForReplay(chapter, false)` matching retail `0x0046e155`.

#### Priority 4, Batch 4 (`Generic`, `objects` — `11,421 B`, 47 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `Generic.obj` (`GenericInit`, `GenericCollide`, `GenericProcess`, `GenericQuery`, `GenericMessage`, `GenericProcessIntroData`) | `0x00453110..0x0045370c` / `0x00454650..0x00454c4c` (`GenericCollide` ICF at `0x004702f0`) | [x] Done | `Generic.h/.cpp` |
| `objects.obj` (`GameDifficultySettings::IsEnabledInGameRADGlow`, `OBJ_Post`, `OBJ_Idle`, `OBJ_CheckObject`, `OBJ_CheckFamily`, `OBJ_CheckObjectFamily`, `OBJ_CheckAbility`, `OBJ_AnimCallback`, `OBJ_SwitchState`, `OBJ_CollideOnlyWithSpheresAndBoxes`, `OBJ_CollideWithAll`, `OBJ_TurnOffCollision`, `OBJ_TurnOnCollision`, `OBJ_PlayAnimOnce`, `OBJ_PlayAnimLoop`, `OBJ_EnableOffensiveCollision`, `OBJ_EnableDefensiveCollision`, `OBJ_InitRADTimers`, `OBJ_ProcessRADTimers`, `OBJ_SetRADDisplayMode`, `OBJ_SetRADScanTarget`, `OBJ_ReportInvalidObject`, `SetWasHitData` x2, `QueryWasHit`, `QueryLastDamageType`, `QueryLastHitAtom`, `QueryLastHitHPrim`, `ObjectCollide`, `ObjectAdditionalCollide`, `OBJ_SetThrowVelocity`, `OBJ_CheckRotation`, `OBJ_InitRADData`, `OBJ_DisplayRADData`, `ObjectProcess`, `ObjectQuery`, `OBJ_SetTrackingThrowDirection`, `OBJ_SetThrowDirection`, `OBJ_Realign`, `ObjectInit`, `OBJ_Throw`) | `0x00531720..0x00533f06` / `0x00533400..0x00535bb7` (`OBJ_ReportInvalidObject` ICF at `0x004702f0`) | [x] Done | `Objects/objects.h/.cpp`, `GameDifficulty.h` |
- **Structs & Retail Verification Notes**:
  - Verified exact retail shifts: `-0x1540` (`Generic.obj`) and `-0x1ce0` to `-0x1cb0` (`objects.obj`), and decoded all switch jump tables directly from `trl.exe` (`GenericQuery` JT1 `1..18` & JT2 `0x55..0x136`; `ObjectQuery` JT1 `1..12`, JT2 `0x17..0xd1`, and JT3 `0x111..0x131`).
  - Added `static_assert`-verified `ObjectData` (`0x08` B), `RADType` (`0x0c` B), `RADInfo` (`0x70` B), `ObjectDTPData` (`0x54` B) & `ObjectDTPData::ObjectHeader` (`0x3c` B with byte-sized model indices `+0x1c..+0x1f` and `RAD_Icon_*`/`RAD_Color_Override` bitfields at `+0x20`), `SoundEffects` (`0x30` B), `SoundGroupAssignments` (`0x18` B), and `GlobalSoundInfo` (`0x20` B); exposed `Player::playerEventHistory` (`+0xb30`) in `player/player.h` and `GameDifficultySettings::IsEnabledInGameRADGlow` in `GameDifficulty.h`.
  - Documented SecuROM-wrapped `objects.obj` helpers (`OBJ_CheckAbility`, `OBJ_CollideOnlyWithSpheresAndBoxes`, `OBJ_CollideWithAll`, `OBJ_TurnOffCollision`, `OBJ_TurnOnCollision`, `OBJ_PlayAnimOnce`, `OBJ_EnableOffensiveCollision`, `OBJ_EnableDefensiveCollision`, `OBJ_InitRADTimers`, `OBJ_SetRADDisplayMode`, `OBJ_SetRADScanTarget`, `QueryWasHit`, `ObjectProcess`), updated 7 `Objects/*.cpp` callers (`weapons.cpp`, `collectibles.cpp`, `breakablestatic.cpp`, `instantpickup.cpp`, `rigidbodybreakable.cpp`, `breakable.cpp`, `turret.cpp`) to match PDB `ERAD_Display`/`uint16_t`/`unsigned int` signatures, and verified full `ObjectInit` dispatch across all 26 object families (`0..0x2a`).

#### Priority 4, Batch 5 (`miniInstance`, `Instance` — `24,203 B`, 109 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `miniInstance.obj` (`MINIINSTANCE_*` — all 23 routines: list/pool alloc, `SetModel`, `KillInstance`, `Find`, link/unlink, `Process`, `CleanUpInstanceList`, `DefaultInit`, `DefaultAnimCallback`, `PlayAnimOnce/Loop`, `IntroduceInstance`, `BirthObjectNoParent`, `RelocateInstances`) | `0x004608f0..0x00461c2a` / `0x00462270..0x004635ba` | [x] Done | `miniInstance.h/.cpp` |
| `Instance.obj` (`INSTANCE_*` & static helpers — all 83 code procs in retail `.text`: pool/list/group, `Deactivate`/`Reactivate`, `ProcessIntro`, `InitEffects`, `AdditionalCollide`/`AnimationFunctions`, `SplineUpdate`/`IntroduceSplineInfo`, `SetupHModelList`, `Query`/`Post`/`Broadcast`, `Find*`, `Handle*`, `Unlink*`, `SoundStream` suite, `SetModel`, `SetCurrentStreamUnitID`, `Hide/UnhideDrawGroup*`, `GetPosFromSegment`, `SetRotation`, `RADInit`, `DeactivateFarInstances`, `DoFade`, `IntroduceCommon1/2`, `BirthCommon`, `PlainDeath`/`KillInstance`, `SetStatsData`, `RelativePosition*`, `LinkToParent*`, `DynamicLinkToParentMarker`, `ChangeLinkNode`, `DefaultAnimCallback`, `SetPositionPlayerFindGround`, `ReallyRemoveInstance`, `CleanUpInstanceList`, `ProcessFunctions`, `DefaultInit`, `SpatialRelationships`, `ReallyRemoveAllChildren`, `GetTargetPosition`, `IntroduceInstance`, `BirthObject*`, `IntroduceSavedInstance*`) | `0x00454480..0x00459200` / `0x00455a80..0x0045a881` | [x] Done | `instance.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Verified zero SecuROM `1bf5` stubs across `miniInstance.obj` (`0x004608f0..0x00461c2a`) and `Instance.obj` (`0x00454480..0x00459200`), and exact retail code offsets (`-0x1980` for `miniInstance.obj`, `-0x1600` to `-0x1680` for `Instance.obj`).
  - Added `static_assert`-verified `MiniInstanceList` (`0xa010` B, removed duplicate/wrong `int` arrays from `MultibodyClient.h/.cpp`), `ObjectEffectData` (`0x04` B in `obtable.h` + fixed `Object::numberOfEffects` at `+0x56` to `int16_t`), `ObjectEffectFXA` (`0x0c` B in `anim/anim.h`), `HInfo` (`0x20` B in `collide.h`), `ObjectStreamSound` (`0x4c` B), `AnimSoundStreamData` (`0x0c` B), `SFXData` (`0x28` B), `SoundStreamHolder` (`0x98` B, mapped to `GameTracker::pad170`), and `evCollideInstanceStatsData` (`0x40` B); fixed `Instance::splineFlags` (`uint16_t`), `targetFrame`/`clipBeg`/`clipEnd`/`targetFade`/`fadeFrames` (`int16_t` widths matching retail `movsx`), and `INSTANCE_BirthObjectAtSegment(Instance*, int, int, int)`.
  - Fixed mislabeled `INSTANCE_BirthCommon` -> `INSTANCE_DefaultInit` at `0x00457a20`, decoded `INSTANCE_DefaultAnimCallback` jump tables (`0x4570d8`, `0x4570e8`, `0x457104`) & `gIntroDataHandlers` (`0x00f15148`), aligned callers (`Objects/rigidbodybreakable.cpp`, `Save/SaveInfo.cpp`, `Objects/turret.cpp`, `camera/cameralook.cpp`), and exposed `INSTANCE_DefaultEmptyAnimCallback`/`INSTANCE_DefaultAnimCallback` in `anim/anim.h`.

#### Priority 4, Batch 6 (`Script`, `Vm`, `Tables` — `22,014 B`, 19 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `Script.obj` (`MultiSpline::GetQuaternion`, `MultiSpline::GetScale`, `SCRIPT_CountFramesInSpline` x2, `SCRIPT_GetSplineFrameNumber`, `SCRIPT_GetMultiSpline`, `SCRIPT_InstanceSplineInit`, `SCRIPT_InstanceSplineSet`, `SCRIPT_InstanceSplineProcess`, `SCRIPT_FadeOutProcess`, `SCRIPT_KillInstance`, `SCRIPT_BgInstanceSplineInit`, `SCRIPT_BgInstanceSplineSet`, `SCRIPT_BgInstanceSplineProcess`) | `0x004651f0..0x00465dd3` / `0x00466bb0..0x00467794` | [x] Done | `script.h/.cpp`, `spline.h` |
| `Vm.obj` (`VM_SetTableToConstant`, `VM_VMObjectSetColor`, `VM_VMObjectSetTable`, `VM_ProcessVMObjectList`) | `0x0046e970..0x0046f2ea` / `0x004702d0..0x00470c54` (`VM_VMObjectSetColor` ICF at `0x004702f0`) | [x] Done | `vm.h/.cpp` |
| `Tables.obj` (`$E3` startup table initializer for `gFloatNormalList[252]`, plus `objectAccess`/`objectFunc` tables retained in `obtable.cpp`) | `0x00ef6170..0x00efa284` / `0x00ef6890..0x00efa995` | [x] Done | `Tables.h/.cpp` |
- **Structs & Retail Verification Notes**:
  - Added `static_assert`-checked `BGObject` (`0x60`), `BGInstance` (`0xf0`), `VMOffsetTable` (`0x28`), and `VMObject` (`0x70`) matching exact retail field widths (`uint16_t flags`, `uint8_t currentDestTable`/`currentIdx` in `VMObject`; `int16_t`/`uint16_t` packed fields in `BGInstance`), added `MultiSpline::GetScale()` to `spline.h`, and replaced duplicate `SCRIPT_*` externs (and mis-annotated `0x00465660` comment) in `instance.cpp` & `Generic.cpp` with `#include "game/script.h"`.
  - Verified exact constants & math in `Script.obj` & `Vm.obj`: `SCRIPT_FadeOutProcess` `0.03125f` (`1/32`) step, `SCRIPT_KillInstance` `SAVE_UndestroyInstance` (`0x005be480`) + `SFXPROG_EndInstanceSounds` (`0x005c7b70`) + `INSTANCE_PlainDeath` (`0x00456770`), SecuROM-wrapped `SCRIPT_InstanceSplineSet` prologue (`0x01bf5764`), `VM_ProcessVMObjectList` (`8.0f / (speed * 30.0f)` timer advance, `CAMERA_SphereIntersectsViewVolume` frustum check, cubic Hermite spline with monotonic extremum tangent clamping for `flags & 0x4000`, and 10-case `0x0046f2bc` algorithmic wave jump table).
  - Extracted and IEEE-754 round-trip verified all 252 precomputed `cdc::Vector3` sphere normals initialized by CRT dynamic initializer `$E3` into `gFloatNormalList[252]` (`0x010f91d0`, PDB `0x010f9fd0`).

#### Priority 4, Batch 7 (`event.obj` — `26,741 B`, 272 procs — **Tier B 100% Complete**)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `event.obj` (`MultiSpline::GetPoint`/`GetVelocity`, `cdc::RenderFSEffect::Reset`, `TRACKSTREAM_*`, `AreAnyLoadsPending`, `HINT_*`, `EVENT_Init`, `EVENT_SoundGroup*`, `EVENT_{New,Process,Create,Play,Stop,Is}Sound*`, `EVENT_*SoundStream*`/`Cinematic*`/`Cine*`, `EVENT_Spawn*`, `EVENT_{Play,Update,Dump}Ambient`, `EVENT_*Water*`, `EVENT_ProcessUnitEventVariableStorage`, `EVENT_LinkInstanceToBSP`, `EVENT_TextureMorph`, `EVENT_*TerrainGroup`, `EVENT_FP_*`, `EVENT_Random`, `EVENT_*Link*ToParent`, `EVENT_BgInstance*`, `EVENT_Instance*`, `EVENT_{Call,Is}Trigger*`, `EVENT_*InputAction*`, `EVENT_*Sun*`, `EVENT_*Music`, `EVENT_LoadLevel`/`*Warp*`/`*Adjacent*`/`MoveToUnit`, `PopMsgDialogAndKillPlayer`, `EVENT_Set*Goal*`, `EVENT_TrackDialog`/`OpenUIScreen`/`PlayMovie`/`SkipCinematic`, `EVENT_RigidBody*`, `EVENT_FindVMObject`/`GetVMObjectIndex`, `EVENT_*PostFilterFX*`, `EVENT_SignalAction`, `EVENT_*TimeTrial*`, `EVENT_EnableBinocularsHUD`, `EVENT_WetDirtyCommand`, `EVENT_DoDamageWithType`, `EVENT_Reward`, `EVENT_UIFadeGroupTrigger`, `EVENT_Player*`, `EVENT_Process`, `EVENT_SegmentVs*`, all 20 `EVENT_{Apply,AtomApply}*`, `EVENT_ApplyCentralForceTowardsModelMarker`, `EVENT_GetDistance*`, `EVENT_GetRelative{Z,X}RotFromInstanceToInstance`, retail ICF debug no-ops) | `0x0042b8d0..0x004312ef` / `0x0042c6b0..0x0043257f` | [x] Done | `event.h/.cpp`, `spline.h`, `player.h`, `cameracollide.h`, `main.h` |
- **Structs & Retail Verification Notes**:
  - Verified `static_assert`-checked `cdc::RenderFSEffect` (`0x1c78` B + 6 nested effect param structs), `HintSystemStruct` (`0x10`), `EventSound` (`0x14`), `_WaterLevelProcess` (`0x24`), `EventSoundStream` (retail `0x30`), and `EventGlobalData` (`0x750`, 407 dispatch entries at `+0x0ec`), added `MultiSpline::GetVelocity()` (`spline.h`), `Player::{playerEvent,enableDeathScream}` (`player.h`), `TerrainGroup::{textureMorphValue,textureMorphStep}` (`cameracollide.h`), and `GameTracker` player/speed fields (`main.h`).
  - Decoded exact retail constants & behavior: `cdc::RenderFSEffect::Reset` diagonal identity LUTs & `0x00ffffff` colors / `sNoise.m_nMaxAlpha = 64` / `sFeedback` defaults, `EVENT_SetPostFilterFXParam`/`ColorParam`/`Palette` switch dispatch & packed `0x80000000` high-bit color convention, `EVENT_SetCinematicPosition` `[0, 2*PI)` turn wrapping, `EVENT_ProcessUnitEventVariableStorage` difficulty-mode (`0`/`1`/`2`) overrides, `EVENT_SignalAction` `Signal` array indexing & `(param <= 1) ? 0 : 1` camera stack slot nibbles, `EVENT_DoDamageWithType` (`0x1000000` + `SetMonsterHitData`), and shared force/box/angle helpers across all 20 `Apply`/`AtomApply` and `SegmentVs*` functions.
  - Replaced duplicate `EVENT_*` externs in `instance.cpp` and `relocateworld.cpp` with `#include "game/event.h"` and compiled zero-warning with `i686-w64-mingw32-g++ -std=c++14 -Wall -Wextra -Werror` and full `trl_decomp_core` + `trl_hook_dll` CMake build.

#### Priority 4, Batch 8 (`bgobject.obj`, `interacts.obj`, `switches.obj`, `modifiable.obj` — `13,140 B`, 41 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `bgobject.obj` (`BGOBJECT_SplineUpdate`, `BGOBJECT_UnlinkFromParent`, `BGOBJECT_LinkToParent`, `BGOBJECT_InitObjects`, `BGOBJECT_DynamicLinkToParent`, `BGOBJECT_Process`) | `0x0041d5f0..0x0041dc07` / `0x0041c5c0..0x0041cbd8` | [x] Done | `bgobject.h/.cpp` |
| `interacts.obj` (`INTERACT_StartInteraction`, `INTERACT_EndInteraction`, `INTERACT_EndAuxInteraction`, `INTERACT_CheckEngagementConditions`, `INTERACT_Process`, `INTERACT_Query`, `INTERACT_MessageHandler`, `INTERACT_Init`) | `0x0052ef00..0x0052f80f` / `0x00530be0..0x005314ef` (+ `0x005e6180` ICF) | [x] Done | `Objects/interacts.h/.cpp`, `Objects/objects.cpp` |
| `switches.obj` (`SWITCH_Query`, `SWITCH_Toggle`, `SWITCH_Set`, `SWITCH_Rotate`, `SWITCH_ProcessIntroData`, `SWITCH_Process`, `SWITCH_Idle`, `SWITCH_Init`) | `0x00542db0..0x00543a69` / `0x00544db0..0x00545a6a` | [x] Done | `Objects/switches.h/.cpp`, `Objects/objects.cpp` |
| `modifiable.obj` (`MODIFIABLE_VerifyState`, `ModObjState::ModObjState`/`~ModObjState`, `MODIFIABLE_InvokeTransition`, `MODIFIABLE_TransitionPossible`, `MODIFIABLE_ConsiderTransition`, `MODIFIABLE_ConsiderTransitionExact`, `MODIFIABLE_ConsiderTransitionDamageType`, `MODIFIABLE_SwitchState`, `MODIFIABLE_ForceReaction`, `MODIFIABLE_Process`, `MODIFIABLE_Query`, `MODIFIABLE_Clear`, `MODIFIABLE_MessageHandler`, `MODIFIABLE_Init` + free wrappers & `MODIFIABLE_ProcessIntroData`) | `0x0052f810..0x00531083` / `0x005314f0..0x00532d64` | [x] Done | `Objects/modifiable.h/.cpp`, `Objects/objects.cpp` |
- **Structs, Enums & Globals Added/Verified**:
  - Added `static_assert`-checked `InteractProp` (`0x38`), `InteractData` (`0x68`), `InteractSaveData` (`0x04`), `_SwitchProp` (`0x54`), `_SwitchData` (`0x90`), `_SwitchSaveData` (`0x20`), `SwitchIntroData` (`0x1c`), `_ModObjExplosionProp` (`0x14`), `_ModObjReactionProp` (`0x24`), `_ModObjStateProp` (`0x1c` + packed `NextPacked()`), `ModObjSaveData` (`0x04`), `ModObjState` (`0x70`), and enums `InteractionType`, `InteractionState`, `eReactionEvent` (`0..18`), plus retail-verified 18-entry `REACTION_FLAGS` (`0x00f170c0` / PDB `seg 3:0x73e8`).
  - Documented SecuROM-wrapped entry points (`INTERACT_EndInteraction` `ds:0x1bf5eac`, `INTERACT_EndAuxInteraction` `ds:0x1bf5e0c`, `MODIFIABLE_TransitionPossible` `ds:0x1bf5ab8`, `MODIFIABLE_SwitchState` `ds:0x1bf5ac8`, `MODIFIABLE_Query` `ds:0x1bf5d90`, `MODIFIABLE_Process` `ds:0x1bf5f20`, `MODIFIABLE_ProcessIntroData` `ds:0x1bf59ec`, `MODIFIABLE_Clear` `ds:0x1bf5bd0`, `MODIFIABLE_MessageHandler` `ds:0x1bf5934`), wired `interacts.h`/`switches.h`/`modifiable.h` into `objects.cpp`, and verified zero-warning builds.

#### Priority 4, Batch 9 (`animatedsimple.obj`, `animated.obj`, `doorplayer.obj`, `pulley.obj` — `11,413 B`, 29 procs)
| Module / Functions | Retail / PDB VAs | Status | Location |
|---|---|---|---|
| `animatedsimple.obj` (`ANIMATEDSIMPLE_Process`, `ANIMATEDSIMPLE_Idle`, `ANIMATEDSIMPLE_Query`, `ANIMATEDSIMPLE_Init`) | `0x00520eb0..0x005214b9` / `0x00522aa0..0x005230aa` | [x] Done | `Objects/animatedsimple.h/.cpp`, `Objects/objects.cpp` |
| `animated.obj` (`ANIMATE_SetAnimMode`, `ANIMATE_ProcessIntroData`, `ANIMATE_Process`, `ANIMATE_MessageHandler`, `ANIMATE_Query`, `ANIMATE_Init`) | `0x0051f860..0x00520eae` / `0x00521390..0x00522a9f` | [x] Done | `Objects/animated.h/.cpp`, `Objects/objects.cpp`, `Objects/collectibles.cpp` |
| `doorplayer.obj` (`DOORPLAYER_Lock`, `DOORPLAYER_Process`, `DOORPLAYER_ProcessIntroData`, `DOORPLAYER_PlayerIsOnEnterSide`, `DOORPLAYER_Query`, `DOORPLAYER_MessageHandler`, `DOORPLAYER_Init`) | `0x0052b510..0x0052bdfb` / `0x0052d1c0..0x0052daac` | [x] Done | `Objects/doorplayer.h/.cpp`, `Objects/objects.cpp` |
| `pulley.obj` (`PULLEY_MessageHandler`, `PULLEY_PulleyJointDestroyedCallback`, `PULLEY_Rope1JointDestroyedCallback`, `PULLEY_Rope2JointDestroyedCallback`, `PULLEY_Query`, `PULLEY_Create`, `PULLEY_Init`, `PULLEY_Process`) | `0x00534810..0x00534f42` / `0x005364c0..0x00536bf3` | [x] Done | `Objects/pulley.h/.cpp`, `Objects/objects.cpp` |
- **Structs, Enums & Globals Added/Verified**:
  - Added `static_assert`-checked `AnimatedSimpleProp` (`0x0e`), `AnimatedSimpleData` (`0x90`), `_AnimatedSimpleSaveData` (`0x0c`), `Dialogue::DialogueProp` (`0x18`), `DrawGroupSetProp` (`0x04`), `DrawGroupControllerProp` (`0x08`), `DrawgroupIntroProp` (`0x04`), `AnimatedProp` (`0x3c`), `AnimatedData` (`0xa0`), `_AnimatedSaveData` (`0x18`), `AnimatedIntroData` (`0x20`), `DoorPlayerAnims` (`0x08`), `DoorPlayerProp` (`0x40`), `DoorPlayerData` (`0x6c`), `DoorPlayerIntroData` (`0x1c`), `DoorPlayerSaveData` (`0x04`), `evObjectDoorData` (`0x10`), `PulleyProp` (`0x1c`), `PulleyData` (`0x70`), `PulleyIntroData` (`0x48`), and enums `eDoorPlayerState`, `PulleyFlags`.
  - Wired `animated.h`, `animatedsimple.h`, `doorplayer.h`, and `pulley.h` into `objects.cpp` and `collectibles.cpp` (replacing manual `extern` blocks) and verified zero-warning MinGW single-TU builds plus full `trl_decomp_core` and `trl_hook_dll` CMake builds.

#### Priority 4, Batch 10 (`rigidBodyUtil.obj`, `rigidbodysimple.obj`, `rigidbodycompound.obj` — `20,552 B`, `52` procs)

| Module | Source / Header | Code Size | Procs | Status |
| :--- | :--- | :--- | :--- | :--- |
| `game/Objects/rigidBodyUtil.obj` | `src/game/Objects/rigidbodyutil.{h,cpp}` | `3,540 B` | 22 | DONE |
| `game/Objects/rigidbodysimple.obj` | `src/game/Objects/rigidbodysimple.{h,cpp}` | `2,338 B` | 4 | DONE |
| `game/Objects/rigidbodycompound.obj` | `src/game/Objects/rigidbodycompound.{h,cpp}` | `14,674 B` | 26 | DONE |

- **Structs, Enums & Globals Added/Verified**:
  - Added `static_assert`-checked `evHideAtomData` (`0x08`), `evSetAtomStateData` (`0x08`), `evGetAtomDataData` (`0x0c`), `GetManualKnockbackData` (`0x14`), `RigidBodySimpleProp` (`0x10`), `RigidBodySimpleData` (`0x80`), `evRigidBodyJointData` (`0x10`), `RigidBodyCompoundJoint` (`0x68`), `RBCompoundSoundHookProp` (`0x04`), `RigidBodyCompoundProp` (`0x2c`), `SplineJointData` (`0x14`), `RbCompoundJointClientData` (`0x08`), `RigidBodyCompoundData` (`0x3f0`), `AtomSaveData` (`0x20`), `JointSaveData` (`0x48`), `RigidBodySaveData` (`0x40`), and enums `RigidBodyCompoundJointType`, `RigidBodyCompoundFlags`, `SplineJointStatus`, `SplineJointPlayback`, `SplineJointState`, `JointSaveFlags`, `RigidBodyCompoundJoint::RigidBodyCompoundJointFlags`.
  - Wired `rigidbodyutil.h`, `rigidbodysimple.h`, and `rigidbodycompound.h` into `rigidbodybreakable.cpp`, `objects.cpp`, `MultibodyClient.cpp`, and `collide.cpp` (replacing manual `extern` declarations) and verified zero-warning MinGW single-TU builds plus full `trl_decomp_core` and `trl_hook_dll` CMake builds.

#### Priority 4, Batch 11 (`cdcCine` Core & Spline — `15,470 B`, 230 procs)

| Module | Source / Header | Code Size | Procs | Status |
| :--- | :--- | :--- | :--- | :--- |
| `cdc/runtime/cdcCine/CineCommand.obj` | `src/cdc/runtime/cdcCine/CineCommand.{h,cpp}` | `247 B` | 7 | DONE |
| `cdc/runtime/cdcCine/CineCommandFactory.obj` | `src/cdc/runtime/cdcCine/CineCommandFactory.{h,cpp}` | `255 B` | 3 | DONE |
| `cdc/runtime/cdcCine/CineEntity.obj` | `src/cdc/runtime/cdcCine/CineEntity.{h,cpp}` | `501 B` | 12 | DONE |
| `cdc/runtime/cdcCine/CineManager.obj` | `src/cdc/runtime/cdcCine/CineManager.{h,cpp}` | `931 B` | 10 | DONE |
| `cdc/runtime/cdcCine/CineSplineInstance.obj` | `src/cdc/runtime/cdcCine/CineSplineInstance.{h,cpp}` | `1,232 B` | 43 | DONE |
| `cdc/runtime/cdcCine/CineSpline.obj` | `src/cdc/runtime/cdcCine/CineSpline.{h,cpp}` | `7,498 B` | 65 | DONE |
| `cdc/runtime/cdcCine/CineLoader.obj` | `src/cdc/runtime/cdcCine/CineLoader.{h,cpp}` | `4,806 B` | 90 | DONE |

- **Structs, Enums & Runtime Verified**:
  - Added foundational `cdcSys` & `cdcMath` types: `HandleOwner` (`0x02`), `HandleData<T>` (`0x08`), `Handle<T>` (`0x04`), `RCObject` (`0x08`), `RCPtr<T>` (`0x04`) in `cdcSys/RCObject.h` (replacing duplicate handle definitions in `game/Objects/turret.h`); `ConstCursor<C>` / `Cursor<C>` (`0x0c`), `Array::resize`/`erase`, and placement-new / range-destruction semantics for non-trivial elements (`RCPtr<CineData>`) in `cdcSys/Array.h`; `Color` (`0x10`) and `RotationLimits` (`0x20`) in `cdcMath/Math.h`.
  - Added `static_assert`-checked `cdcCine` core & spline types: `CineActor` (`0x04`), `CineEntity` (`0x04`), `EditCineEntity` (`0x30`), `CineCamera` (`0x40`), `CineEntityEntry` (`0x08`), `CineEntityFactory` (`0x0c`), `NodeActivateData` (`0x1c`), `CineCommandBase` (`0x04`), `RuntimeCineCommand` (`0x04`), `StringCineCommand` (`0x08`), `CameraSelectCineCommand` (`0x08`), `CineCommandEntry` (`0x0c`), `CineCommandFactory` (`0x0c`), `CineManager` (`0x10`), `SplineDescriptor` (`0x08`), `NodeDescriptor` (`0x0c`), `CineCommands` (`0x0c`), `ConstCineCommandsIter`/`CineCommandsIter` (`0x0c`), `TimeCommandPair`/`ConstTimeCommandPair` (`0x08`), `CineNode` (`0x04`), `OneAxisNode` (`0x0c`), `CommandNode` (`0x14`), `CineThreeDNode` (`0x50`), `CineSpline` (`0x14`), `OneTrackSpline<T>` (`0x20`), `CommandSpline`/`FOVSpline`/`DirectorSpline`/`MasterCommandSpline` (`0x20`), `CineThreeDSpline` (`0x64`), `CineData` (`0x80`), `FloatRamp` (`0x01`), `CineSplineInstance`/`DirectorSplineInstance`/`FOVSplineInstance` (`0x08`), `MasterCommandSplineInstance` (`0x1c`), `CineThreeDSplineInstance` (`0x44`), `CineDataInstance` (`0xe0`), `DataLoader` (`0x14`), `CineLoader` (`0x18`), and enums `CineSplineType`, `CinSubSplineType`, `CineractiveControlTypes`.
  - Verified exact retail bezier evaluation math (`GetPosAndVelOnSplineSegment` `0x005e4150`, `GetOneAxisXAndVOnSplineSegment` `0x005e42f0`), binary cine version `2` / marker `0x1234` loader paths (`0x005e2f30..0x005e3c20`), string relocation (`RelocateStrings`), and factory/manager lifecycles (with temporary `SwitchToCineCamera` & `CineController::{Create,Destroy}` forward declarations until Batch 12); passed zero-warning MinGW `-std=c++14 -Wall -Wextra -Werror` single-TU builds across all 7 Batch 11 TUs + `turret.cpp` and full `trl_decomp_core` + `trl_hook_dll` CMake build.

#### Priority 4, Batch 12 (`CineController`, `CDCCine` & Game Cine Commands — `24,522 B`, 268 procs)

| Module | Source / Header | Code Size | Procs | Status |
| :--- | :--- | :--- | :--- | :--- |
| `cdc/runtime/cdcCine/CineController.obj` | `src/cdc/runtime/cdcCine/CineController.{h,cpp}` | `8,498 B` | 41 | DONE |
| `game/ResidentCinematic.obj` | `src/game/ResidentCinematic.{h,cpp}` | `1,421 B` | 21 | DONE |
| `game/GameCineEntity.obj` | `src/game/GameCineEntity.{h,cpp}` | `1,496 B` | 37 | DONE |
| `game/CDCCine.obj` | `src/game/CDCCine.{h,cpp}` | `5,570 B` | 63 | DONE |
| `game/GameCineCommand.obj` | `src/game/GameCineCommand.{h,cpp}` | `7,537 B` | 106 | DONE |

- **Structs, Interfaces & Retail Verification**:
  - Added `SList<T>` (`0x04`), `CineActionInterval` (`0x14`), `CineController` (`0x90`), spline kinematics helpers (`GetSplinePosAndVel`, `GetOneAxisXAndV`, `GetThreeAxisXAndV`, `CalcRotForVelAndRoll`), and timeline playback/stepping (`SetPositions`, `AdvanceAnimToTimeWithinSegment`, `InterleavedAdvanceAnimAndApplyCineCommands`, `AdvanceSplinesToTime`, `RegressSplineToTime`, `SetTime`, `Simulate`, `StartBlockingCine`, `StartAmbientCine`) in `cdc/runtime/cdcCine/CineController.{h,cpp}`; fixed `CineEntity::UpdateAnimState(float*, AnimMotion*, void*)` signature and wired `CineManager.cpp` / `CineCommand.cpp` directly to the real headers.
  - Added Batch 13 forward interface `CinematicHandler` (`0x04`), 13-slot `CinematicHandlerHost` (`0x08`, virtual destructor verified at slot `[12]`, replacing duplicate declaration in `g2/instncg2.cpp`), and `ResidentCinematic` (`0x2c`) ring-buffer streaming/playback controller in `game/ResidentCinematic.{h,cpp}`.
  - Added `GameCineEntity` (`0x14`) actor attachment, visibility toggling, unit-aware `STREAM_SetInstancePosition` / `animatedGeoms->UpdateGeomTransforms`, and `MULTIBODY_LegacyLineProbe` floor snap in `game/GameCineEntity.{h,cpp}`.
  - Added all 15 `RuntimeCineCommand` subclasses (`Hide` `0x08`, `HideActor` `0x0c`, `DebugText` `0x0c`, `Animate` `0x1c`, `Cinematic` `0x20`, `ScreenWipe` `0x0c`, `Sound` `0x0c`, `Sound2D` `0x0c`, `ScriptMessage` `0x0c`, `Floor` `0x08`, `CameraShake` `0x18`, `FSFX` `0x11c`, `EffectOnce` `0x0c`, `Cineractive` `0x10`, `Timescale` `0x118`) and `RegisterGameCineCommands()` in `game/GameCineCommand.{h,cpp}`.
  - Added `CineToStart` (`0x0c`) and full game-side cutscene/camera/trigger/relocation/load-dump glue in `game/CDCCine.{h,cpp}` (and added `MultiplexStream` vtable slots `+0x30..+0x38` in `game/event.h`), wiring `event.cpp`, `collectibles.cpp`, and `relocateworld.cpp` to `game/CDCCine.h`; passed zero-warning MinGW `-std=c++14 -Wall -Wextra -Werror` builds across all 11 TUs and full `trl_decomp_core` + `trl_hook_dll` CMake build.

#### Priority 4, Batch 13 (`CinematicHandler` & Zoom Helper — `12,051 B`, 49 procs — **Priority 4 100% Complete**)
- `game/CinematicHandler.obj` (`12,051 B`, `0x00420fe0..0x00423fdf`, 49 procs):
  - Created `src/game/CinematicHandler.h` & `src/game/CinematicHandler.cpp` implementing `CinematicHandler` (`0x04`), `CinematicHandlerHost` (`0x08`, 13-slot vtable), `CinematicHandlerImpl` (`0xf0`) with all PDB-verified nested structs (`FloatChannel` `0x10`, `IntroEntry` `0x08`, `Anchor` `0x0c`, `Skeleton` `0x80`, `Trigger` `0x08`), and `CAMERA_UpdateZoomGameValue(float projDist, float minProjDist)` (`0x004210f0`).
  - Implemented static 256 KB ring buffer (`s_cinematicRingBuffer`) & 16 KB subtitle ring buffer paths, RLE `FloatChannel` decoding, `ReadPreamble` / `ReadHeader`, `TakeControl` / `ReleaseControl`, `DirectInstance` (bone transform hierarchy, scale inheritance, root bone/stream unit updates, shadow ground probe), `DirectCamera` (cut/weighted matrix, `-pi/2` X-axis alignment, Euler gimbal-lock bypass when identity anchor, FOV Taylor `tan` projection distance + `CAMERA_UpdateZoomGameValue`), `ProcessSubtitle` (language/forced-subtitle filtering, `Subtitle::Add`, `SAVE_RememberDialogue`), `GetStreamingUnitIDFromPoint` (`MULTIBODY_LegacyLineProbe` + `COLLIDE_Signals`), and `NextFrame` (rewind on scrub, trigger dispatch, cloth sync/relaxation on camera cuts, debug timecode HUD).
  - Fixed `CinematicHandler::Create` signature in `ResidentCinematic.{h,cpp}` to match the PDB 4-arg prototype (`Create(CinematicHandlerHost*, bool cameraControl, bool restorePositions, int endTriggerID)`) and `#include "game/CinematicHandler.h"`; passed zero-warning MinGW `-std=c++14 -Wall -Wextra -Werror` single-TU builds across `CinematicHandler.cpp`, `ResidentCinematic.cpp`, `CDCCine.cpp`, `GameCineCommand.cpp`, `instncg2.cpp`, and `event.cpp`, plus full `trl_decomp_core` + `trl_hook_dll` CMake build.

#### Priority 3, Batch 1 (`cdcPlanner` Primitives, Area & Island — `7,319 B`, 40 procs)
- `cdc/runtime/cdcPlanner/PlanSys.obj` (`69 B`, `0x005f56b0..0x005f56f4`, 2 procs):
  - Created `src/cdc/runtime/cdcPlanner/PlanSys.{h,cpp}` with `cdc::PlanLog` (`0x04`), `cdc::BasePtr` (`0x04`), `cdc::SArray<T>` (`0x04`), `cdc::Box` (`0x20`), `cdc::LineSegment` (`0x20`), planner grid/height constants, and `AddPlanLog` / `DeleteAllPlanLogs` (`s_logs[10]` at `0x0117a420`).
- `cdc/runtime/cdcPlanner/PlanRender.obj` (`157 B`, `0x005f4af0..0x005f4b47`, 3 procs):
  - Created `src/cdc/runtime/cdcPlanner/PlanRender.{h,cpp}` with `cdc::PlanRender` (`0x04`), `SetPlanRender`, `SetDrawOrigin`, and globals `s_pPlanRender` (`0x0117a400`) & `s_origin` (`0x0117a410`).
- `cdc/runtime/cdcPlanner/PlanMath.obj` (`684 B`, `0x005f4830..0x005f4ae6`, 4 procs):
  - Created `src/cdc/runtime/cdcPlanner/PlanMath.{h,cpp}` implementing `GetClosestPointToLineSegment`, `DistanceFromPointToLineSegment2D`, `Round`, and `GetDistToBox`.
- `cdc/runtime/cdcPlanner/Area.obj` (`4,644 B`, `0x005e84e0..0x005e9750`, 18 procs):
  - Created `src/cdc/runtime/cdcPlanner/Area.{h,cpp}` with PDB-verified bitfield layouts `cdc::AreaRef` (`0x02`), `cdc::AEdge` (`0x08`), `cdc::APortal` (`0x0c`), `cdc::Area` (`0x0c`), `cdc::IRT` (`0x08`), and full retail implementations of `AEdge::GetLocalStartPos`, `APortal::GetPortalSrcPos`, `Area::GetPos`, `IRT::IsIslandReachable`, `Area::CountPortals`, `IsPosInArea2D`, `GetClosest2DPosInArea`, `SnapPosIntoArea`, `GetOtherEndOfPortal` (both overloads), `AnyDynAreaIslandMatches`, `AreaRef::GetDistanceToPos`, `FloodFillToFindObstacleEdgesWithinDist2D`, and `FloodFillToFindClosestEdgePos2D`.
- `cdc/runtime/cdcPlanner/Island.obj` (`1,765 B`, `0x005eff90..0x005f06cd`, 13 procs):
  - Created `src/cdc/runtime/cdcPlanner/Island.{h,cpp}` with `cdc::IslandMap` (`0x7f8`), `cdc::BuildIslandMap` (`0x100`), `cdc::IDSet` (`0x14`), `cdc::AreaDBaseHeader` (`0x64`), `cdc::ActiveAreaIterator` (`0x5ea190`/`0x5ea200`), and `cdc::AreaDBase` (`0x980`), implementing `IslandMap`, `BuildIslandMap`, `IDSet`, `GetReachableIslands`, `AreaDBase::FixUpIslandMapForOneIsland`, and `AreaDBase::InitializeIslandMap`; passed zero-warning MinGW `-std=c++14 -Wall -Wextra -Werror` single-TU builds across all 5 TUs and full `trl_decomp_core` + `trl_hook_dll` CMake build.

#### Priority 3, Batch 2 (`cdcPlanner` Polygon & Convexification Pipeline — `15,050 B`, 63 procs)
- `cdc/cdcSys/Allocator.h`:
  - Extended `cdc::List<T>` (`0x04`) with `iterator`, `const_iterator`, `begin()`, `end()`, `empty()`, `size()`, `clear()`, `insert()`, `erase()`, `splice()` (`0x005f5fc0`), `pop_back()`, `back()`, copy ctor/assignment, and default `ListAlloc<NodeSize>::s_alloc` definition.
- `cdc/runtime/cdcPlanner/Polyline.obj` (`6,353 B`, `0x005f5700..0x005f701b`, 26 procs):
  - Created `src/cdc/runtime/cdcPlanner/Polyline.{h,cpp}` with `cdc::OverlapSpec`, `cdc::EdgeType`, `cdc::PolySeg` (`0x20`), `cdc::Polyline` (`0x04`), `cdc::PortalLink` (`0x20`), `cdc::BuildArea` (`0x1c`), and `cdc::AreaSet` (`0x0c`), implementing `DoesLineSegementIntersectPolylineSection`, both `DoesLineSegementIntersectPolyline` overloads, `GetSharedEdgeIters`, `ComputeAreas`, `CalcCentroid`, `IsPosInsideNonConvexPolyline2D`, `GetDistFromPosToBuildArea`, `DoesPolylineContainPoint`, `RemoveNearlyCoincidentVerticies2D`, `GridSnapPolyline`, `GetClosestBuildAreaToPos`, `Polyline::Swap`, `Polyline::Reverse`, `BuildArea::AddIfAdj`, `BuildArea::RemoveAdj`, `RemoveColinearSegmentsOfTheSameTypeWhichAreNotShared`, `CombineIfStillConvex`, `CombinePolylinesMaintainingConvexity`, and `AreaSet::~AreaSet`.
- `cdc/runtime/cdcPlanner/SurfaceSplit.obj` (`2,021 B`, `0x005f7050..0x005f78c8`, 7 procs):
  - Created `src/cdc/runtime/cdcPlanner/SurfaceSplit.{h,cpp}` with `cdc::PPos` (`0x30`), implementing `CalcUnitVecForCorner`, `CreatePPosArrayFromPolyline`, `CombineExteriorPolylineAndOneInteriorPolyline`, and `SpliceHolesIntoExteriorPolyline`.
- `cdc/runtime/cdcPlanner/Convexify2d.obj` (`4,597 B`, `0x005ed530..0x005ee84f`, 19 procs):
  - Created `src/cdc/runtime/cdcPlanner/Convexify2d.{h,cpp}` with `cdc::CPos` (`0x08`), `cdc::CVert` (`0x1c`), `cdc::CSide` (`0x08`), and `cdc::CTri` (`0x20`), implementing `LeftOfSeg`, `DoSegsIntersect`, `WouldDiagonalIntersectOtherEdges`, `InCone`, `InitEars`, `Triangulate`, `CanAdjTriBeAdded`, `GetTypeOfEdgeAfterVert`, `ExtractConvexArea`, `ExtractConvexAreas`, and both `Convexify2d` overloads.
- `cdc/runtime/cdcPlanner/WriteAreas.obj` (`2,079 B`, `0x005f78d0..0x005f8120`, 11 procs):
  - Created `src/cdc/runtime/cdcPlanner/WriteAreas.{h,cpp}` with `cdc::BatchMap<BuildArea*, AreaRef>` (`0x10`, `Find` at `0x005f7a30`), implementing `ConstructArea`, `ConstructPortal`, `GetAdjBuildAreaForEdge`, `WriteBinaryArea`, `GetNumBytesForBinaryImage`, and `WriteBinaryAreaBlock`; passed zero-warning MinGW `-std=c++14 -Wall -Wextra -Werror` single-TU builds across all 9 `cdcPlanner` TUs and full `trl_decomp_core` + `trl_hook_dll` CMake build.

---

## Next Targets in Execution Queue

### Modding Decompilation Roadmap (`tr7.pdb` Audit)
Excludes CRT/SDK libraries, third-party `cdc/3rdparty/fmod_cd/fmod.lib` (23 objs), the auto-generated `DefaultPC.obj` shader blob (9,069,288 B), and fully completed modules above. Modules marked `[PARTIAL]` have early skeleton/subset files in `src/` and still need full retail verification/completion.

| Priority | Category | Unstarted `.obj`s | Unstarted `.text` | Partial `.obj`s | Combined `.text` |
|---|---|---:|---:|---:|---:|
| **1** | Player State Machine & Actions | 0 | 0 B | 1 (`player.obj`) | **294,341 B** |
| **2** | Weapons, Combat & Inventory | 0 | 0 B | 0 | **0 B** |
| **3** | AI / Enemies / NPCs | 0 | 0 B | 2 (`enemybehaviorb.obj`, `enemystateb.obj`) | **179,904 B** |
| **4** | Events, Scripting & DTP Data | 0 | 0 B | 0 | **0 B** |
| **5** | Rendering, FX & UI/HUD | 47 (`92/139` done) | 159,402 B | 2 (`PCDeviceManager.obj`, `gamewindow.obj`) | **159,402 B** |
| — | *Supporting Runtime, Audio, Input & Platform* | 42 | 99,357 B | 2 (`Camera.obj`, `inpsku.obj`) | *130,124 B* |

#### Priority 1: Player State Machine & Actions (`294,341 B` remaining — **`playerlib.obj` 100% DONE**; 23 modules completed, 1 partial `player.obj`)
- **Core Player & State Framework**:
  - `game/player/player.obj` (`294,341 B`, 1,177 procs) `[PAUSED / PARTIAL — early 199-LOC stub in src/game/player/player.cpp]`
  - ~~`game/player/playerlib.obj` (`70,944 B` / `69.3 KB`, 198/198 procs)~~ `[DONE — 100% COMPLETE]` (`src/game/player/playerlib.{h,cpp}`)
    - **Part 1 (Procs 1–114: PDB `0x005a3d40..0x005a942f` / retail `0x005a1470..0x005a6b4b`, `21,442 B` / `20.9 KB`)** `[DONE]`: All 17 PDB-verified structs & enums with `static_assert` checks (`EHeavyWeap`, `StickQuadrant`, `SInvItem` `0x08`, `SInvList` `0x0c`, `SenseTarget` `0x14`, `SMeleeData` `0x20`, `evActionLookAroundData` `0x18`, `HitFlashInfo` `0x1c`, `ReticleData` `0x18`, `ReticleDrawData` `0x348`, `TranslateAdjustor` `0x30`, `GeneralAlphaTable` `0x1c`, `ProxyShape` `0x20`, `EngagementProp` `0x1c`, `MantleData` `0x30`, `QuadrantAngles` `0x10`, `Idle` `0x24`) and all 114 Part 1 procedures (75 clean retail x86 + 39 small SecuROM-wrapped helpers reconstructed from PDB + sibling retail functions): core movement/rotation/water/controllers, inventory & weapon basics, reticle/indicator 2D helpers, combat flags/rulesets, stick/ground control zones, aerial assault, mantle detection, falling damage, death scream, alignment & engagement user-transform.
    - **Part 2 (Procs 115–176: PDB `0x005a9430..0x005af94f` / retail `0x005a6b60..0x005ad047`, `25,756 B` / `25.2 KB`, 62 procs)** `[DONE]`: Added `AnimTarget` (`0x10`), `PrimAirAttachAnimTarget` (`0x60`), `HPoleAirAttachAnimTarget` (`0xa0`) with `static_assert` size checks, and implemented all 62 Part 2 procedures (52 clean retail x86 + 10 SecuROM-wrapped helpers reconstructed from PDB + sibling retail functions): `playerInvSelectWeapon`, `playerInvReset`, `playerInvGiveItem`, `playerInvTestAutopickup`, `razGetHeldWeapon`, `playerUpdateAnimProcInterp`, `playerSetCombatProcStatus`, both `razSwitchVAnim` overloads, `razInitCollision`, `playerUpdateTargetPos`, `RAZIEL_DebugHurtRaziel`, `razInitIdle`, `razDefaultIdle`, `razProcessIdle`, `PLAYER_TestVerticalSpace`, `playerOkToStand`, `playerInvProcessAimBlend`, `playerInvGetThrowData`, `playerGetTarget`, `playerGetVictim`, `playerInvUseItem`, `turnTowards`, `playerFindTargetPosition`, `playerDrawSpriteWorld`, `playerDrawCombatReticle`, `playerInvEnterLockMode`, `playerInvStartLockCameraControl`, `playerInvEndLockCameraControl`, `playerTurnToSlideTackle`, `playerLookAtProcess`, `TranslateAdjustor::Update`, `GeneralAlphaTable::GetValue`, `PLAYER_GetAttachedToVelocity`, `PrimAirAttachAnimTarget::UpdateUserTransform`, `HPoleAirAttachAnimTarget::UpdateUserTransform`, `playerInitiateAerialAssault`, `playerKillAerialAssault`, `PLAYER_ProcessRunLag`, `GetBindPosePos`, `ComputeLinearVelocity`, `ComputeAngularVelocity`, `PLAYER_SetWorldUserTransform`, `PLAYER_SetWorldUserTransformAfterAnimTransform`, `PLAYER_CalcPushPullAttachment`, `PLAYER_CalcPhysicsRollAttachment`, `PLAYER_CalcJoyAngle`, `razAlignYMoveRot`, both `razRequestVAnimCharacterSwitch` overloads, `PLAYER_ShouldTrySafeGrab`, `PLAYER_FindSafeGrabLedge`, `playerInvSetState`, `playerDrawCombatLock`, `playerInvEnterIndicatorMode`, `playerInvEndCombatMode`, `playerProcessCombatLock`, `PrimAirAttachAnimTarget::PickSequence`, `HPoleAirAttachAnimTarget::PickSequence`, `PLAYER_WorldToLocal`, `PLAYER_LocalToWorld`, `playerInvGrappleBlingProcess`.
    - **Part 3 (Procs 177–198: PDB `0x005af950..0x005b56a8` / retail `0x005ad050..0x005b2da8`, `23,746 B` / `23.2 KB`, 22 procs)** `[DONE]`: Added `LowerBodyTuneData` (`0x14`) with `static_assert` layout checks and implemented all 22 Part 3 procedures (20 clean retail x86 + 2 SecuROM-wrapped helpers `playerCheckWeaponReload`, `playerInvScriptGiveItem` reconstructed from PDB + sibling retail functions): `playerDeactivateRagdoll`, `playerActivateRagdoll` (full 15-bone ragdoll setup with exact masses/radii/joint axes/limits), `PLAYER_VectorToLinearFourBlend`, `PLAYER_UpdateLowerBodyAnimation`, `PLAYER_SetStandingUpon`, `playerCheckWeaponReload`, `playerEndGearUse`, `playerInvPutItemAway`, `playerInvCreateItem`, `playerInvScriptGiveItem`, `PLAYER_DrawIndicators`, `playerStartAttack`, `playerInvHandleAnimDone`, `PLAYER_GetVelocity`, `PLAYER_WeaponCheat`, `razEngageObject`, `playerStartGearUse`, `playerInvInit`, `playerInvSelectFromList`, `playerHandleWeaponsFire`, `playerInvProcess`, `playerHandleCombatMessages`. Verified with zero-warning MinGW `-Wall -Wextra -Werror` in both default and `-DTRL_USE_RETAIL_GLOBALS` modes + full MinGW CMake Release build (`trl_decomp_core` + `trl_hook_dll`).
  - ~~`game/player/playerjumptargeting.obj` (`13,903 B`, 29 procs)~~ `[DONE — Batch 8]`
  - ~~`game/state.obj` (`6,050 B`, 78 procs — `StateMachine`, `StateObj`, `MessageQueue`)~~ `[DONE — Batch 3]`
  - ~~`game/player/steering.obj` (`6,395 B`, 15 procs)~~ `[DONE — Batch 2]`
  - ~~`game/player/NativePlayer.obj` (`3,073 B`, 64 procs)~~ `[DONE — Batch 1]`
  - ~~`game/player/control.obj` (`2,251 B`, 12 procs)~~ `[DONE — Batch 1]`
  - ~~`game/player/playerforcemanager.obj` (`628 B`, 4 procs)~~ `[DONE — Batch 1]`
  - ~~`game/player/PlayerIK.obj` (`29 B`, 2 procs)~~ `[DONE — Batch 1]`
- **World Traversal, Markup, Cloth/IK & Swimming**:
  - `game/EnvironmentalAwareness.obj` (`17,060 B`) `[DONE]` (`src/game/EnvironmentalAwareness.{h,cpp}` — all 11 functions instruction-by-instruction retail-verified: `PhysicsCheckBlockers`, `PhysicsDecoupleLinkedMove`, `PhysicsApplyWeightToBody`, `PhysicsDefaultCheckSwimResponse`, `PHYSICS_CheckSlopeSlide`, `PhysicsDoLinkedMove`, `PhysicsCheckSwim`, `PhysicsFindEDR`, `PhysicsCheckEdgesAndWalls`, `PhysicsCheckLinkedMove`, `PhysicsCheckGravity`)
  - ~~`game/forwarddynamics.obj` (`12,626 B`, 39 procs — hair/cloth dynamics)~~ `[DONE — Batch 10]`
  - ~~`game/Objects/watervolume.obj` (`8,493 B`, 10 procs)~~ `[DONE — Batch 7]`
  - ~~`game/WorldRep/WorldRep.obj` (`7,136 B`, 17 procs)~~ `[DONE — Batch 5]`
  - ~~`game/markup.obj` (`6,756 B`, 31 procs)~~ `[DONE — Batch 4]`
  - ~~`game/Objects/ropeobj.obj` (`4,448 B`, 8 procs)~~ `[DONE — Batch 6]`
  - ~~`game/InverseKinematics.obj` (`1,702 B`, 6 procs)~~ `[DONE — Batch 5]`
  - ~~`game/WorldRep/MarkupTargeting.obj` (`1,657 B`, 4 procs)~~ `[DONE — Batch 4]`
  - ~~`game/Objects/zipline.obj` (`911 B`, 7 procs)~~ `[DONE — Batch 5]`
  - ~~`game/WaterProxy.obj` (`204 B`, 2 procs)~~ `[DONE — Batch 5]`
  - ~~`game/IKCloth.obj` (`183 B`, 1 proc)~~ `[DONE — Batch 5]`
- **Player Vehicle Riding & Track**:
  - `game/Objects/splinevehicleobj.obj` (`18,897 B`) `[DONE]` (`src/game/Objects/splinevehicleobj.{h,cpp}` — all 23 functions retail-verified against `trl.exe` & `tr7.pdb`: `SPLINEVEHICLEOBJ_WheelJointDestroyed`, `SPLINEVEHICLEOBJ_KillEnemy`, `SPLINEVEHICLEOBJ_SetSplineJointPlayback` [SecuROM-wrapped], `SPLINEVEHICLEOBJ_Collide`, `SPLINEVEHICLEOBJ_SnapToTerrain`, `SPLINEVEHICLEOBJ_DestroyJoint`, `SPLINEVEHICLEOBJ_CheckForCrash`, `SPLINEVEHICLEOBJ_AddWheel`, `SPLINEVEHICLEOBJ_DoLineSegmentsIntersectOnXYPlane`, `SPLINEVEHICLEOBJ_MakeAvoidanceDecision`, `SPLINEVEHICLEOBJ_DoAvoidance`, `SPLINEVEHICLEOBJ_UpdateWheelsAndSuspension`, `SPLINEVEHICLEOBJ_UpdateSpline` [SecuROM-wrapped], `SPLINEVEHICLEOBJ_Process`, `SPLINEVEHICLEOBJ_CalcLean`, `SPLINEVEHICLEOBJ_SplineJointCallback`, `SPLINEVEHICLEOBJ_AnimateSegments`, `SPLINEVEHICLEOBJ_UpdatePose` [SecuROM-wrapped], `SPLINEVEHICLEOBJ_HookupJoint` x2, `SPLINEVEHICLEOBJ_MessageHandler`, `SPLINEVEHICLEOBJ_Init`, `SPLINEVEHICLEOBJ_AdditionalCollide`, `SPLINEVEHICLEOBJ_Query`)
  - ~~`game/Objects/vehicleobj.obj` (`11,704 B`, 18 procs)~~ `[DONE — Batch 9]`
  - ~~`game/VehicleSection/TrackStream.obj` (`3,980 B`, 18 procs)~~ `[DONE — Batch 6]`
  - ~~`game/VehicleSection/VehicleMovement.obj` (`2,388 B`, 24 procs)~~ `[DONE — Batch 6]`

#### Priority 2: Weapons, Combat & Inventory (`0 B` remaining — **100% COMPLETE** across all 19 Tier A–F Batch 1–10 modules)
- **Tier A (Progression, Difficulty, Unlocks & Chapter Loadout — Batch 1)**:
  1. ~~`game/GameDifficulty.obj` (`26 B`, 1 proc)~~ `[DONE — Batch 1]`
  2. ~~`game/Rewards.obj` (`1,914 B`, 17 procs)~~ `[DONE — Batch 1]`
  3. ~~`game/stats.obj` (`478 B`, 3 procs)~~ `[DONE — Batch 1]`
  4. ~~`game/unlocks.obj` (`1,888 B`, 10 procs)~~ `[DONE — Batch 1]`
  5. ~~`game/TimeTrial.obj` (`290 B`, 2 procs)~~ `[DONE — Batch 1]`
  6. ~~`game/chronicle.obj` (`1,931 B`, 12 procs)~~ `[DONE — Batch 1]`
- **Tier B (Pickups & Checkpoints — Batch 2)**:
  7. ~~`game/Objects/instantpickup.obj` (`743 B`, 4 procs)~~ `[DONE — Batch 2]`
  8. ~~`game/Objects/collectibles.obj` (`2,555 B`, 6 procs)~~ `[DONE — Batch 2]`
- **Tier C (Breakables Base, Fire & Destructibles — Batch 3–5)**:
  9. ~~`game/Objects/breakable.obj` (`2,842 B`, 9 procs)~~ `[DONE — Batch 3]`
  10. ~~`game/Objects/flammable.obj` (`3,763 B`, 16 procs)~~ `[DONE — Batch 3]`
  11. ~~`game/Objects/breakableincidental.obj` (`4,958 B`, 15 procs)~~ `[DONE — Batch 4]`
  12. ~~`game/Objects/breakablestatic.obj` (`4,582 B`, 14 procs)~~ `[DONE — Batch 4]`
  13. ~~`game/Objects/rigidbodybreakable.obj` (`8,941 B`, 18 procs)~~ `[DONE — Batch 5]`
- **Tier D (Projectiles & Throwables/Explosives — Batch 6–7)**:
  14. ~~`game/Objects/projectiles.obj` (`2,272 B`, 7 procs)~~ `[DONE — Batch 6]`
  15. ~~`game/Objects/chuckable.obj` (`25,514 B`, 55 procs)~~ `[DONE — Batch 7]`
- **Tier E (Weapons, RigidBody Weapons & Player Gear — Batch 8–9)**:
  16. ~~`game/Objects/weapons.obj` (`9,759 B`, 18 procs)~~ `[DONE — Batch 8]`
  17. ~~`game/Objects/rigidbodyweapon.obj` (`4,180 B`, 6 procs)~~ `[DONE — Batch 8]`
  18. ~~`game/Objects/gear.obj` (`7,472 B`, 14 procs)~~ `[DONE — Batch 9]`
- **Tier F (Mounted Turrets & Magnetic Cannon — Batch 10)**:
  19. ~~`game/Objects/turret.obj` (`14,233 B`, 36 procs)~~ `[DONE — Batch 10]`

#### Priority 3: AI / Enemies / NPCs (`179,904 B` partial remaining — 33/35 genuine retail-verified DONE; 2/35 `[PARTIAL]`)
- **Tier 1 — `cdcPlanner` Navigation & Pathfinding (`0 B` remaining — **100% COMPLETE**, 16/16 DONE)**:
  - **Batch 1 (`cdcPlanner` Primitives, Area & Island — `7,319 B` — COMPLETE)**:
    1. ~~`cdc/runtime/cdcPlanner/PlanSys.obj` (`69 B`, 2 procs — planner log hooks)~~ `[DONE — Batch 1]`
    2. ~~`cdc/runtime/cdcPlanner/PlanRender.obj` (`157 B`, 3 procs — debug render hooks)~~ `[DONE — Batch 1]`
    3. ~~`cdc/runtime/cdcPlanner/PlanMath.obj` (`684 B`, 4 procs — 2D segment/box distance & rounding)~~ `[DONE — Batch 1]`
    4. ~~`cdc/runtime/cdcPlanner/Area.obj` (`4,644 B`, 18 procs — `Area`, `AEdge`, `APortal`, `IRT`, `SnapPosIntoArea`)~~ `[DONE — Batch 1]`
    5. ~~`cdc/runtime/cdcPlanner/Island.obj` (`1,765 B`, 13 procs — `IslandMap`, `BuildIslandMap`, `IDSet`)~~ `[DONE — Batch 1]`
  - **Batch 2 (`cdcPlanner` Polygon & Convexification Pipeline — `15,050 B` — COMPLETE)**:
    6. ~~`cdc/runtime/cdcPlanner/Polyline.obj` (`6,353 B`, 26 procs)~~ `[DONE — Batch 2]`
    7. ~~`cdc/runtime/cdcPlanner/Convexify2d.obj` (`4,597 B`, 19 procs)~~ `[DONE — Batch 2]`
    8. ~~`cdc/runtime/cdcPlanner/SurfaceSplit.obj` (`2,021 B`, 7 procs)~~ `[DONE — Batch 2]`
    9. ~~`cdc/runtime/cdcPlanner/WriteAreas.obj` (`2,079 B`, 11 procs)~~ `[DONE — Batch 2]`
  - **Batch 3 (`cdcPlanner` Boolean Ops, AreaDBase & Obstacles — `25,846 B` — COMPLETE)**:
    10. ~~`cdc/runtime/cdcPlanner/Boolean.obj` (`7,423 B`, 26 procs)~~ `[DONE — Batch 3]`
    11. ~~`cdc/runtime/cdcPlanner/AreaDBase.obj` (`7,908 B`, 43 procs)~~ `[DONE — Batch 3]`
    12. ~~`cdc/runtime/cdcPlanner/Obstacle.obj` (`10,515 B`, 42 procs)~~ `[DONE — Batch 3]`
  - **Batch 4 (`cdcPlanner` Search, ExtractPath, Manager & Runtime — `20,257 B` — COMPLETE)**:
    13. ~~`cdc/runtime/cdcPlanner/PlanSearch.obj` (`2,835 B`, 11 procs)~~ `[DONE — Batch 4]`
    14. ~~`cdc/runtime/cdcPlanner/ExtractPath.obj` (`6,182 B`, 17 procs)~~ `[DONE — Batch 4]`
    15. ~~`cdc/runtime/cdcPlanner/PlanManager.obj` (`5,836 B`, 32 procs)~~ `[DONE — Batch 4]`
    16. ~~`game/CdcPlannerRuntime.obj` (`5,404 B`, 49 procs)~~ `[DONE — Batch 4]`
- **Tier 2 — NPC Dialogue & AttackWave Spawning (`0 B` remaining — **100% COMPLETE**, 2/2 DONE)**:
  - **Batch 5 (`DialogueManager` & `AttackWave` — `14,774 B` — COMPLETE)**:
    17. ~~`game/DialogueManager.obj` (`2,409 B`, 16 procs)~~ `[DONE — Batch 5]`
    18. ~~`game/Stream/AttackWave.obj` (`12,365 B`, 75 procs)~~ `[DONE — Batch 5]`
- **Tier 3 — Legacy Monster Helpers & Core Enemy Infrastructure (`0 B` remaining — **100% COMPLETE**, 12/12 DONE)**:
  - **Batch 6 (`Monster` & Enemy Process/Data/API Core — `37,577 B` — COMPLETE)**:
    19. ~~`game/Monster/monster.obj` (`82 B`, 1 proc)~~ `[DONE — Batch 6]`
    20. ~~`game/Monster/monlib.obj` (`36 B`, 3 procs)~~ `[DONE — Batch 6]`
    21. ~~`game/enemy/enemydebug.obj` (`356 B`, 4 procs)~~ `[DONE — Batch 6]`
    22. ~~`game/enemy/enemyprocess.obj` (`1,702 B`, 17 procs)~~ `[DONE — Batch 6]`
    23. ~~`game/enemy/enemydata.obj` (`27,498 B`, 225 procs)~~ `[DONE — Batch 6]`
    24. ~~`game/enemy/enemyapi.obj` (`7,903 B`, 50 procs)~~ `[DONE — Batch 6]`
  - **Batch 7 (Enemy Helpers, Senses, Nav & Messaging — `44,574 B` — COMPLETE)**:
    25. ~~`game/enemy/enemyhelper.obj` (`7,040 B`, 30 procs)~~ `[DONE — Batch 7]`
    26. ~~`game/enemy/enemysenses.obj` (`8,132 B`, 33 procs)~~ `[DONE — Batch 7]`
    27. ~~`game/enemy/enemynav.obj` (`10,521 B`, 48 procs)~~ `[DONE — Batch 7]`
    28. ~~`game/enemy/enemymessage.obj` (`18,881 B`, 66 procs)~~ `[DONE — Batch 7]`
  - **Batch 8 (Enemy Locomotion, Anim & Ragdoll Control — `34,915 B` — COMPLETE)**:
    29. ~~`game/enemy/enemymove.obj` (`17,653 B`, 89 procs)~~ `[DONE — Batch 8]`
    30. ~~`game/enemy/enemyanim.obj` (`17,262 B`, 37 procs)~~ `[DONE — Batch 8]`
- **Tier 4 — Enemy State Machine, Behavior Trees & Archetype/Boss Controllers (`179,904 B` partial remaining — 3/5 DONE, 2/5 `[PARTIAL]`)**:
  - **Batch 9 (Enemy State & Behavior Base + Behavior Trees — `18,902 B` — COMPLETE)**:
    31. ~~`game/enemy/enemystate.obj` (`11,566 B`, 396 procs)~~ `[DONE — Batch 9]`
    32. ~~`game/enemy/enemybehavior.obj` (`4,226 B`, 238 procs)~~ `[DONE — Batch 9]`
    33. ~~`game/enemy/enemybehaviorc.obj` (`3,110 B`, 12 procs — `Soldier`, `SoldierMeatTurret`, `ForceMonster`, `ForceMonsterRedux`, `Takamoto`, `Rutland`, `Animal`, `SeaSerpent`)~~ `[DONE — Batch 9]`
  - **Batch 10 (Concrete Enemy Behavior Evaluators — `77,446 B` — `[PARTIAL]`)**:
    34. `game/enemy/enemybehaviorb.obj` (`77,446 B`, 423 procs — 885 LOC condensed implementation; needs full retail disassembly) `[PARTIAL]`
  - **Batch 11 (Concrete Enemy & Boss State Controllers — `102,458 B` — `[PARTIAL]`)**:
    35. `game/enemy/enemystateb.obj` (`102,458 B`, 509 procs — 528 LOC condensed implementation; needs full retail disassembly) `[PARTIAL]`

#### Priority 4: Events, Scripting & DTP Data (`0 B` remaining — **100% COMPLETE**; 45 Batch 1–13 modules completed)
- **Tier A — DTP Resolve Sections, Relocation, Spec & Save/GameValue Foundations (`0 B` remaining — **100% COMPLETE**, Batch 1–3)**:
  - **Batch 1 (Resolve & DTP Section Loaders — `7,154 B`)**:
    1. ~~`game/resolve/ResolveSection.obj` (`341 B`, 11 procs)~~ `[DONE — Batch 1]`
    2. ~~`game/resolve/GenericSection.obj` (`91 B`, 8 procs)~~ `[DONE — Batch 1]`
    3. ~~`game/resolve/DTPDataSection.obj` (`433 B`, 13 procs)~~ `[DONE — Batch 1]`
    4. ~~`game/resolve/ShaderLibSection.obj` (`2,224 B`, 21 procs)~~ `[DONE — Batch 1]`
    5. ~~`game/resolve/Resolve.obj` (`4,065 B`, 16 procs)~~ `[DONE — Batch 1]`
  - **Batch 2 (Relocation, Stream Sections, Specialisation, Spline & Demo — `13,388 B`)**:
    6. ~~`game/Specialisation.obj` (`173 B`, 2 procs)~~ `[DONE — Batch 2]`
    7. ~~`game/demo.obj` (`245 B`, 3 procs)~~ `[DONE — Batch 2]`
    8. ~~`game/reloc.obj` (`2,070 B`, 16 procs)~~ `[DONE — Batch 2]`
    9. ~~`game/Stream/RelocateWorld.obj` (`2,458 B`, 13 procs)~~ `[DONE — Batch 2]`
    10. ~~`game/Stream/ComponentStream.obj` (`3,014 B`, 7 procs)~~ `[DONE — Batch 2]`
    11. ~~`game/Spline.obj` (`5,428 B`, 24 procs)~~ `[DONE — Batch 2]`
  - **Batch 3 (GameValue & SaveInfo — `15,573 B`)**:
    12. ~~`game/GameValue.obj` (`3,638 B`, 42 procs)~~ `[DONE — Batch 3]`
    13. ~~`game/Save/SaveInfo.obj` (`11,935 B`, 64 procs)~~ `[DONE — Batch 3]`
- **Tier B — Object/Instance Core, Generic, Tables & Script/Event VM (`0 B` remaining — **100% COMPLETE**, Batch 4–7)**:
  - **Batch 4 (Generic & Base Objects — `11,421 B`)**:
    14. ~~`game/Generic.obj` (`1,514 B`, 6 procs)~~ `[DONE — Batch 4]`
    15. ~~`game/Objects/objects.obj` (`9,907 B`, 41 procs)~~ `[DONE — Batch 4]`
  - **Batch 5 (Instance & miniInstance — `24,203 B`)**:
    16. ~~`game/miniInstance.obj` (`4,831 B`, 23 procs)~~ `[DONE — Batch 5]`
    17. ~~`game/Instance.obj` (`19,372 B`, 86 procs)~~ `[DONE — Batch 5]`
  - **Batch 6 (Script, VM & Tables — `22,014 B`)**:
    18. ~~`game/Script.obj` (`2,963 B`, 14 procs)~~ `[DONE — Batch 6]`
    19. ~~`game/Vm.obj` (`2,406 B`, 4 procs)~~ `[DONE — Batch 6]`
    20. ~~`game/Tables.obj` (`16,645 B`, 1 proc / object+script tables)~~ `[DONE — Batch 6]`
  - **Batch 7 (Event System — `26,741 B`)**:
    21. ~~`game/event.obj` (`26,741 B`, 272 procs)~~ `[DONE — Batch 7]`
- **Tier C — Interactive, Puzzle & Rigid-Body World Objects (`0 B` remaining — 100% COMPLETE, Batch 8–10)**:
  - **Batch 8 (BG, Interacts, Switches & Modifiable — `13,140 B` — COMPLETE)**:
    22. ~~`game/bgobject.obj` (`1,515 B`, 6 procs)~~ `[DONE — Batch 8]`
    23. ~~`game/Objects/interacts.obj` (`2,271 B`, 8 procs)~~ `[DONE — Batch 8]`
    24. ~~`game/Objects/switches.obj` (`3,217 B`, 8 procs)~~ `[DONE — Batch 8]`
    25. ~~`game/Objects/modifiable.obj` (`6,137 B`, 19 procs)~~ `[DONE — Batch 8]`
  - **Batch 9 (Animated Objects, Doors & Pulleys — `11,413 B` — COMPLETE)**:
    26. ~~`game/Objects/animatedsimple.obj` (`1,528 B`, 5 procs)~~ `[DONE — Batch 9]`
    27. ~~`game/Objects/animated.obj` (`5,855 B`, 6 procs)~~ `[DONE — Batch 9]`
    28. ~~`game/Objects/doorplayer.obj` (`2,240 B`, 8 procs)~~ `[DONE — Batch 9]`
    29. ~~`game/Objects/pulley.obj` (`1,790 B`, 10 procs)~~ `[DONE — Batch 9]`
  - **Batch 10 (Rigid-Body Util, Simple & Compound — `20,552 B` — COMPLETE)**:
    30. ~~`game/Objects/rigidBodyUtil.obj`~~ (`3,540 B`, 22 procs) [DONE — Batch 10]
    31. ~~`game/Objects/rigidbodysimple.obj`~~ (`2,338 B`, 4 procs) [DONE — Batch 10]
    32. ~~`game/Objects/rigidbodycompound.obj`~~ (`14,674 B`, 26 procs) [DONE — Batch 10]
- **Tier D — Cinematics Runtime (`cdcCine`) & Game Cutscene Handler (`0 B` remaining — **100% COMPLETE**, Batch 11–13)**:
  - **Batch 11 (`cdcCine` Core & Spline — `15,470 B` — COMPLETE)**:
    33. ~~`cdc/runtime/cdcCine/CineCommand.obj` (`247 B`, 7 procs)~~ `[DONE — Batch 11]`
    34. ~~`cdc/runtime/cdcCine/CineCommandFactory.obj` (`255 B`, 3 procs)~~ `[DONE — Batch 11]`
    35. ~~`cdc/runtime/cdcCine/CineEntity.obj` (`501 B`, 12 procs)~~ `[DONE — Batch 11]`
    36. ~~`cdc/runtime/cdcCine/CineManager.obj` (`931 B`, 10 procs)~~ `[DONE — Batch 11]`
    37. ~~`cdc/runtime/cdcCine/CineSplineInstance.obj` (`1,232 B`, 43 procs)~~ `[DONE — Batch 11]`
    38. ~~`cdc/runtime/cdcCine/CineSpline.obj` (`7,498 B`, 65 procs)~~ `[DONE — Batch 11]`
    39. ~~`cdc/runtime/cdcCine/CineLoader.obj` (`4,806 B`, 90 procs)~~ `[DONE — Batch 11]`
  - **Batch 12 (`CineController`, `CDCCine` & Game Cine Commands — `24,522 B` — COMPLETE)**:
    40. ~~`cdc/runtime/cdcCine/CineController.obj` (`8,498 B`, 41 procs)~~ `[DONE — Batch 12]`
    41. ~~`game/ResidentCinematic.obj` (`1,421 B`, 21 procs)~~ `[DONE — Batch 12]`
    42. ~~`game/GameCineEntity.obj` (`1,496 B`, 37 procs)~~ `[DONE — Batch 12]`
    43. ~~`game/CDCCine.obj` (`5,570 B`, 63 procs)~~ `[DONE — Batch 12]`
    44. ~~`game/GameCineCommand.obj` (`7,537 B`, 106 procs)~~ `[DONE — Batch 12]`
  - **Batch 13 (`CinematicHandler` — `12,051 B` — COMPLETE)**:
    45. ~~`game/CinematicHandler.obj` (`12,051 B`, 49 procs)~~ `[DONE — Batch 13]`

#### Priority 5: Rendering, FX & UI/HUD (`159,402 B` remaining — 92/139 genuine retail-verified DONE; 47/139 `[STUB / SCAFFOLDING]` + 2 pre-existing `[PARTIAL]`)
- **Tier 1 — HUD, UI, Menus, Fonts & Debug Draw (`0 B` remaining — **100% COMPLETE**, 46/46 DONE)**:
  - **Batch 1 (2D Draw, HUD Meters, HUD Layer, Hints, Subtitles & Font — `9,474 B` — COMPLETE, retail-verified)**:
    1. ~~`game/Draw2D.obj` (`232 B`)~~ `[DONE — Batch 1]`
    2. ~~`game/HUDMeter.obj` (`299 B`)~~ `[DONE — Batch 1]`
    3. ~~`game/subtitle.obj` (`1,285 B`)~~ `[DONE — Batch 1]`
    4. ~~`game/hudlayer.obj` (`1,502 B`)~~ `[DONE — Batch 1]`
    5. ~~`game/hints.obj` (`1,591 B`)~~ `[DONE — Batch 1]`
    6. ~~`game/font.obj` (`4,565 B`)~~ `[DONE — Batch 1]`
  - **Batch 2 (Debug Draw, Model Viewer & Movie/Subtitle Playback — `16,644 B` — COMPLETE, retail-verified)**:
    7. ~~`game/pc/MovieSubtitles.obj` (`921 B`)~~ `[DONE]` (`src/game/pc/MovieSubtitles.{h,cpp}` — all 4 methods retail-verified against `trl.exe` & `tr7.pdb`: `MovieSubtitles::MovieSubtitles` `0x004020d0`, `~MovieSubtitles` `0x004020e0`, `Load` `0x00402110`, `Process` `0x00402330`)
    8. ~~`game/mdlview.obj` (`1,252 B`)~~ `[DONE]` (`src/game/mdlview.{h,cpp}` — all 3 live retail functions instruction-by-instruction verified against `trl.exe` & `tr7.pdb`: `MDLVIEW_InitInstance` `0x004605b0`, `MDLVIEW_IntroduceInstance` `0x00460680`, `MDLVIEW_Camera` `0x004607e0`; 4 debug-only PDB symbols stripped by `/OPT:REF` in retail)
    9. ~~`game/pc/movie/movie.obj` (`1,621 B`)~~ `[DONE]` (`src/game/pc/movie/movie.{h,cpp}` — all 11 functions retail-verified against `trl.exe` & `tr7.pdb`: `BinkFormatFromD3DFORMAT` `0x00415f30`, `MOVIE_GetMoviePath` `0x00415fa0`, `MOVIE_StartPlay` `0x00416050`, `MOVIE_NextFrame` `0x004161b0`, `MOVIE_DisplayFrame` `0x004162c0`, `MOVIE_StopPlay` `0x004163f0`, `MOVIE_Play` `0x00416470`, plus ICF `MOVIE_Open`/`MOVIE_Loaded`/`MOVIE_Close`/`MOVIE_SetFileSystem`)
    10. ~~`game/debug.obj` (`12,850 B`)~~ `[DONE]` (`src/game/debug.{h,cpp}` — all 25 live retail functions `0x00425750..0x004269fc` + 7 ICF no-op draw helpers instruction-by-instruction verified against `trl.exe` & `tr7.pdb`: `CheatCodes::IsActionAllowed`/`Process`, `DEBUG_ApplyCheatCode`, `DEBUG_Process`, 10 static `handle_line_type_*` handlers, `DEBUG_SkipCinematic`, `DEBUG_ReloadCurrentLevel`, `DEBUG_ChapterSelect`, `DEBUG_FatalError`, `DEBUG_TriggerAllFadeGroups`, `DEBUG_UpdateFog`/`FogRestore`, `DEBUG_DisplayStatus`, `DEBUG_ViewChapters`, `DEBUG_ToggleWideScreen`, `DEBUG_Draw`, `DEBUG_FlyCam`; debug-only PDB functions stripped by `/OPT:REF` in retail)
  - **Batch 3 (UI Framework Core: Style, Memory, Command, Fade, Scrollbar, Text, Animation, System & Mouse — `16,365 B` — COMPLETE, retail-verified)**:
    11. ~~`game/menu/UIStyle.obj` (`34 B`)~~ `[DONE]` (`src/game/menu/UIStyle.{h,cpp}` — `UIStyleText::SetDefault` `0x004f8380` / PDB `0x004f9eb0`, exact PDB `UITextAlignment` & `UIStyleText` with `color = 0x80808080`)
    12. ~~`game/menu/UIConcreteTextLog.obj` (`50 B`)~~ `[DONE]` (`src/game/menu/UIConcreteTextLog.{h,cpp}` — `UILevelDialogueTextLogFill` `0x004e96a0` / PDB `0x004eab90`, fills `UIItemTextLog` from `SAVE_GetDialogueCount`/`SAVE_GetDialogueText`)
    13. ~~`game/menu/menu.obj` (`104 B`)~~ `[DONE]` (`src/game/menu/menu.{h,cpp}` — `menu_finish_pop` `0x004e7600` & `MENU_Init` `0x004e7630`, exact PDB `menu_t`/`menu_stack_t`/`menu_item_t`)
    14. ~~`game/menu/menuutil.obj` (`540 B`)~~ `[DONE]` (`src/game/menu/menuutil.{h,cpp}` — `menu_get_ctrl` `0x004e7d70` / PDB `0x004e92f0`, exact PDB `menu_ctrl_t` + mouse/gamepad/pause-mode dispatch + `PCMOUSE_HideCursor`)
    15. ~~`game/menu/UIDebug.obj` (`831 B`)~~ `[DONE]` (`src/game/menu/UIDebug.{h,cpp}` — verified both `DrawTVSafe` PDB `0x004ec1b0` & `UIDebug_Draw` PDB `0x004ec3a0` dead-stripped by `/OPT:REF` in retail `trl.exe`)
    16. ~~`game/menu/UISystemGame.obj` (`563 B`)~~ `[DONE]` (`src/game/menu/UISystemGame.{h,cpp}` — all 7 methods retail-verified `0x004f87c0..0x004f8a2b`: `LoadMansionUI`, `InitInGameUI`, `InitFrontEndUI`, `GetScreen`, `GetMenu`, ctor/dtor; `"uimansion"` streaming + `>= 7000` mansion ID dispatch)
    17. ~~`game/menu/UICommandManager.obj` (`697 B`)~~ `[DONE]` (`src/game/menu/UICommandManager.{h,cpp}` — all 9 functions retail-verified `0x004e8d90..0x004e9069`: `UICommandCloseScreenFn`, `PopCommand`, `ExecuteTopYesFn`, `ExecuteTopNoFn`, `Process`, `Init`, `PushCommand`, `cdc::ArrayImpl` helpers; exact PDB `UICommandData` `0x28`)
    18. ~~`game/menu/UIScrollbar.obj` (`823 B`)~~ `[DONE]` (`src/game/menu/UIScrollbar.{h,cpp}` — `UIScrollbar::Draw(UIItem*, int, int, int)` `0x004f8040` / PDB `0x004f9b70`, exact PDB `UIScrollbar` `0x1c` + widescreen scaling + `UIMouse` region + `RND_DrawQuad`)
    19. ~~`game/menu/UIButtonConfig.obj` (`965 B`)~~ `[DONE]` (`src/game/menu/UIButtonConfig.{h,cpp}` — all 7 functions retail-verified `0x004e89a0..0x004e8d85`: exact PDB `Button` `0x48` with 22 mapped button specs from `gGameDB+0x10`)
    20. ~~`game/menu/UISystem.obj` (`1,058 B`)~~ `[DONE]` (`src/game/menu/UISystem.{h,cpp}` — all 18 functions retail-verified `0x004f83b0..0x004f87bb`: `"uigeneral"`/`"uifrontend"` streaming, `MarkFrontEndDump`, screen/menu ID range routing)
    21. ~~`game/menu/UIMemoryManager.obj` (`1,142 B`)~~ `[DONE]` (`src/game/menu/UIMemoryManager.{h,cpp}` — all 13 live retail functions `0x004f3220..0x004f36ad` + 2 `/OPT:REF` helpers: exact PDB `LinearMemoryManager` `0x2c`, dual main/HUD pools, alignment modes `0..3`, heap fallback)
    22. ~~`game/menu/UIFadeGroup.obj` (`1,384 B`)~~ `[DONE]` (`src/game/menu/UIFadeGroup.{h,cpp}` — all 8 functions retail-verified `0x004eacc0..0x004eb26f`: exact PDB `UIFadeGroupType` `0..18` & `UIFadeGroupData` `0x20`, 30 Hz tick timers, `DYNSFX_StartSfx`, combat/low-health/screen-fade triggers)
    23. ~~`game/menu/UIText.obj` (`1,678 B`)~~ `[DONE]` (`src/game/menu/UIText.{h,cpp}` — all 3 functions retail-verified `0x004f8a30..0x004f90cf`: `SecondsToHoursMinsSecs`, `UIText::GetEndOfLine`, `UIText::Draw` with UTF-8 word wrap, widescreen scaling, alignment, `UIMouse::AddRegion`, global fade alpha)
    24. ~~`game/menu/UIAnimation.obj` (`2,462 B`)~~ `[DONE]` (`src/game/menu/UIAnimation.{h,cpp}` — all 16 functions retail-verified `0x004e7f90..0x004e899f`: exact PDB `UIAnimColor`/`Trans`/`Scale`/`Sound`/`Set`/`GroupSets`/`Run` inline keyframe arrays, cross-kind `MOD`/`ADD`/`ABS` blending, `UIAnimStack` push/pop, `DYNSFX_StartSfx`)
    25. ~~`game/menu/UIMouse.obj` (`4,034 B`)~~ `[DONE]` (`src/game/menu/UIMouse.{h,cpp}` — all 18 live retail functions `0x004f5fc0..0x004f6dd5` + 1 `/OPT:REF` `DrawRegions`: exact PDB `RegionType` `0..8` & `Region` `0x40`, full `ProcessHit` 8-way switch for menu items/meters/data lists/scrollbars/textlogs/arrows, `EndGetRegions` widescreen arrows)
  - **Batch 4 (UI Widgets: `UIItem` Hierarchy & Data Lists — `0 B` remaining — COMPLETE, 15/15 DONE, retail-verified)**:
    26. ~~`game/menu/UIItemSlider.obj` (`808 B`)~~ `[DONE]` (`src/game/menu/UIItemSlider.{h,cpp}` — all 14 live retail functions `0x004f0de0..0x004f1163`: exact PDB `UIItemSlider` `0x2c`, `fnTable` `0x00f16b6c` thunks with self-loop & flag `0x4000`/`0x8000` guards, `DrawSlider` with `GetAnchor` & `UIDrawInfo` `0xe0`, `ProcessSlider` auto horizontal/vertical axis & sign detection)
    27. ~~`game/menu/UIItemInventory.obj` (`1,111 B`)~~ `[DONE]` (`src/game/menu/UIItemInventory.{h,cpp}` — all 18 live retail functions `0x004eced0..0x004ed350`: exact PDB `UIInventoryItemSelector` `0x08` & `UIItemInventorySelector` `0x0c`, `fnTable` `0x00f169dc`, `GetSelectedItem` pickup/equipped player inventory matching, `Process` DoBack/DoFront dispatch)
    28. ~~`game/menu/UIItemGroupSelector.obj` (`1,373 B`)~~ `[DONE]` (`src/game/menu/UIItemGroupSelector.{h,cpp}` — all 19 live retail functions `0x004ec220..0x004ec6d4`: exact PDB `UIGroupItemSelector` `0x08` & `UIItemGroupSelector` `0x1c`, `fnTable` `0x00f1695c`, two-pass exact `GetItemForValue`, `ProcessSelector` wrap-around & change sound, `DrawSelector` DoBack/DoFront transitions & anchor save/restore)
    29. ~~`game/menu/UIItemImage.obj` (`1,922 B`)~~ `[DONE]` (`src/game/menu/UIItemImage.{h,cpp}` — all 14 live retail functions `0x004ec6e0..0x004ecec7`: 5 `UIImageManager` 16-slot refcounted/delayed-free image cache methods + 9 `UIItemImage` methods, exact PDB `UIImageItem` `0x40` / `UIItemImageRunData` `0x10` / `UIItemImage` `0x84`, widescreen `"none"` check, dynamic load, `IMAGE_DrawRGBA`/`RGB`)
    30. ~~`game/menu/UIItemRect.obj` (`1,946 B`)~~ `[DONE]` (`src/game/menu/UIItemRect.{h,cpp}` — all 12 live retail functions `0x004eece0..0x004ef3e6` + 2 ICF-shared helpers: exact PDB `UIStyleRect` `0x08` / `UIItemRectRunData` `0x20` / `UIItemRect` `0x50`, dual fade-group max alpha, `> 1.4f` pixel-to-normalized scaling, `regHeightAdjustID`, widescreen `wideXOffset`, animated `textureAnims` timer, `UIApplyHideFunction`, `RND_DrawQuad`)
    31. ~~`game/menu/UIItemTextSelector.obj` (`1,977 B`)~~ `[DONE]` (`src/game/menu/UIItemTextSelector.{h,cpp}` — all 18 live retail functions `0x004f2bf0..0x004f3213`: exact PDB `UITextItemSelector` `0x0c` & `UIItemTextSelector` `0x20`, `fnTable` `0x00f16cac`, `DrawTextA` active draw vs `UpdateAnimOnly` `0x004f20f0`, `ProcessText` read-only `0x8000` flag & `0x0406` menu engage cycling)
    32. ~~`game/menu/UIItemTextLog.obj` (`2,370 B`)~~ `[DONE]` (`src/game/menu/UIItemTextLog.{h,cpp}` — all 15 live retail functions `0x004f2340..0x004f2bef`: exact PDB `UITextLine` `0x10` & `UIItemTextLog` `0x3c`, `fnTable` `0x00f16c6c`, 3-list `prevLines`/`visibleLines`/`nextLines` scrolling & credits auto-scroll with top/bottom fade, `UIScrollbar::Draw` + `UIMouse::UpdateRegionTypeScrollbarTextLog`, `AppendText` word-wrap, `Init` static entries vs `0x00f16c64` fill-fn dispatch)
    33. ~~`game/menu/UIItemModel.obj` (`2,852 B`)~~ `[DONE]` (`src/game/menu/UIItemModel.{h,cpp}` — all 13 live retail functions `0x004ee160..0x004eecd9`: exact PDB `UIStyleModel` `0x04` / `UIItemModelRun` `0x110` / `UIItemModel` `0x4c`, `fnTable` `0x00f16a64`, `UIModel_InitInstance`, `LoadInstance` streaming & anim blend setup, `PositionObjectForCamera` 3D camera projection/Euler/stick Z-rotation)
    34. ~~`game/menu/UIItemRoundedRect.obj` (`2,941 B`)~~ `[DONE]` (`src/game/menu/UIItemRoundedRect.{h,cpp}` — all 10 live retail functions `0x004ef3f0..0x004eff34` + 3 ICF-shared with `UIItemRect`: exact PDB `UIItemRoundedRect` `0x4c`, `fnTable` `0x00f16aec`, `DrawRoundedRect` quarter-ellipse triangle fan `RND_DrawTriangles`, `DrawRect` 3 quads + 2/4 corners with `flatBottom` bit 12)
    35. ~~`game/menu/UIItemMeter.obj` (`3,292 B`)~~ `[DONE]` (`src/game/menu/UIItemMeter.{h,cpp}` — all 12 live retail functions `0x004ed360..0x004ee154`: exact PDB `UIMeterColorRange` `0x14` / `UIMeterChangeAnim` `0x1c` / `UIItemMeter` `0x58`, `fnTable` `0x00f16a24`, `UIMeterChangeAnim::Update` decay timer, `ProcessMeter` vertical/inverted/sound/menu dispatch, `DrawMeter` background items, widescreen, mouse region, flashing color ranges, UV-transpose & dual `RND_DrawQuad`)
    36. ~~`game/menu/UIItemRRectOutline.obj` (`3,750 B`)~~ `[DONE]` (`src/game/menu/UIItemRRectOutline.{h,cpp}` — all 11 live retail functions `0x004eff40..0x004f0dd4`: exact PDB `UIItemRRectOutline` `0x50`, `fnTable` `0x00f16b2c`, `DrawRoundedRect` quarter-ellipse outline quad strip via `RND_DrawQuad`, `DrawRect` thickness aspect scaling, 4 border quads + 2/4 rounded outline corners with `flatBottom` bit 12)
    37. ~~`game/menu/UIDataList.obj` (`3,770 B`)~~ `[DONE]` (`src/game/menu/UIDataList.{h,cpp}` — all 27 live retail functions `0x004e96e0..0x004eacb8`: 9 `UIDataItem` + 4 `UIDataDefn` + 14 `UIDataList` methods, exact PDB `UIDataItemRun` `0x14` / `UIDataItemRects` `0x04` / `UIDataItem` `0x10` / `UIDataDefn` `0x44` / `UIDataListRun` `0x28` / `UIDataList` `0x2c`, `0x00f16898` create-fn table, selector trans anim `10`, scrollbar & `UIMouse` region updates, `GameValue 0x111/0x112` counts)
    38. ~~`game/menu/UIItemText.obj` (`4,276 B`)~~ `[DONE]` (`src/game/menu/UIItemText.{h,cpp}` — all 26 live retail functions `0x004f1170..0x004f2330`: 13 `UIItemStaticText` + 6 `UIItemEditText` + 7 `UIItemDynamicText` methods, exact PDB `UIItemStaticTextRun` `0x1c` / `UIItemStaticText` `0x24` / `UIItemEditText` `0x3c` / `UIItemDynamicText` `0x30`, `fnTable`s `0x00f16bac`/`0x00f16be8`/`0x00f16c24`, `g_regHeights[24]` height registration, `SecondsToHoursMinsSecs`/`"ERROR OOM"`, `NoDrawTextUpdateAnim`)
    39. ~~`game/menu/UIItem.obj` (`4,009 B`)~~ `[DONE]` (`src/game/menu/UIItem.{h,cpp}` — all 30 live retail functions `0x004eb270..0x004ec218`: 10 `UIDrawInfo` + 5 `UIItem` + `UIApplyHideFunction` + 14 `UIItemGroup`, exact PDB `UIColorDrawAnim`/`UITransDrawAnim`/`UIScaleDrawAnim`/`UIDrawAnim`/`UIDrawInfo` `0xe0`/`UIItemFnTable` `0x3c`/`UIItem` `0x08`/`UIItemGroup` `0x24`, exact 16-entry `UIItemType` vtable switch, `CheckGroupLoop` cycle detection, `UIItemGroup_Draw` vertical stacking & `onVisStartAnim`)
    40. ~~`game/menu/UIConcreteDataList.obj` (`3,067 B`)~~ `[DONE]` (`src/game/menu/UIConcreteDataList.{h,cpp}` — all 17 live retail functions `0x004e9070..0x004e9691` + ICF `UIDefaultDataListCreate`: `UIDataItem_GetUniqueID`, `UIDataItems_MatchID`, `UIUnlockablesDataListCreate`, `UIPlayerGearDataListCreate`, `UILevelDialogueGetText`/`Create`, `UISGSaveGamesIsUpdated`/`UISGLoadGamesIsUpdated`, `UISGSaveGameSelectProcess`/`UISGLoadGameSelectProcess`, `UIControllerConfigIsUpdated`/`SelectProcess`/`GetText`/`DataList`, `UISGGetSaveText`, `UISGSaveGamesDataList`/`UISGLoadGamesDataList`)
  - **Batch 5 (Screens, Menus & Menu Command Dispatch — `0 B` remaining — COMPLETE, 6/6 DONE, retail-verified)**:
    41. ~~`game/menu/menucommandfe.obj` (`1,705 B`)~~ `[DONE]` (`src/game/menu/menucommandfe.{h,cpp}` — all 8 live retail functions `0x004e7680..0x004e7d60`: `menucommand_FEStartGame`, `menucommand_FENewGame`, `menucommand_FELoadGame`, `menucommand_FELoadLevel`, `menucommand_FELoadRecentMansionLevelCommand`, `menucommand_FESelectGamePushScreen`, `menucommand_FELoadMRGamePushScreen`, `menucommand_XboxPcFENewGame`)
    42. ~~`game/menu/UIMenuHandler.obj` (`3,135 B`)~~ `[DONE]` (`src/game/menu/UIMenuHandler.{h,cpp}` — all 22 handler & display-mode functions `0x004f5450..0x004f5fba` + 3 ICF no-op handlers: `UIMenuDefaultInputHandler`, `UIHUDInventoryMenuHandler`, `UICancelCloseMenuHandler`, `UIOKMessageMenuHandler`, `UIActionBtnMenuHandler`, `UIXboxLive*Handler`, `UITestDisplayModeHandler`, `UIApplyDisplaySettingsHandler`, `UIButtonConfigHandler`, `LookupUIMenuHandler` 14-entry table `0x00f16d50`, `OrderDisplayModes`, `UIDisplayModeHandler`, `GetPrev/NextWidth/HeightModeIndex`, `GetCurrentDisplayMode/RefreshRateIndex`)
    43. ~~`game/menu/mainmenu.obj` (`4,004 B`)~~ `[DONE]` (`src/game/menu/mainmenu.{h,cpp}` — all 8 live retail functions `0x004e6620..0x004e75f8` + 4 ICF no-op helpers: `MAINMENU_SetTitleUnitForChapter` 13-chapter switch, `MAINMENU_WaitForLoadCompletion`, `MAINMENU_PollUnitSwitch` 4-state transition machine, `MAINMENU_LoadBgUnit`/`IsBgUnitLoaded`, `MAINMENU_SetupTitleCamera`, `MAINMENU_Draw`, `MAINMENU_Run` full title loop with `"1.2 May 10 2006"` version overlay, fades & music ramp)
    44. ~~`game/menu/UIScreen.obj` (`4,444 B`)~~ `[DONE]` (`src/game/menu/UIScreen.{h,cpp}` — all 43 PDB functions `0x004f6de0..0x004f8039` + ICF `UIDynMenuNoSetupFn`: 10 `UIScreen` lifecycle/anim/draw/process methods + 32 `UIScreenManager` stack, HUD, dialog, z-offset, registered-data & scene-render methods, exact PDB `UIScreen` `0x20` & `UIExtraScreenData`)
    45. ~~`game/menu/UIMenu.obj` (`7,191 B`)~~ `[DONE]` (`src/game/menu/UIMenu.{h,cpp}` — all 45 PDB functions `0x004f36b0..0x004f544f`: `UIMenuLookup`, 12 `UIMenuItem` methods + 32 `UIMenu` methods, exact PDB `UIStyleMenu` `0x30` / `UIMenuRun` `0x1c` / `UIMenuItem` `0x68` / `UIMenu` `0x28` / `UIInitInfo` `0x0c`, widescreen anchor scaling, selector trans anim `10`, `UIMouse` region registration, disable/hide function dispatch, state machine)
    46. ~~`game/menu/menucommand.obj` (`7,774 B`)~~ `[DONE]` (`src/game/menu/menucommand.{h,cpp}` — all 124 PDB functions + 3 retail PC gamepad patch functions `0x004e4160..0x004e661f`: `UIMenu::IsOpen`, all `menucommand_*` / `MENUMEMCARD_*` / `DoDumpAllLevelsAndInstances` / `DumpUnusedFrontEndObjects`, `InitAxesComboList` / `SetCurrentAxesCombo` / `ApplySelectedAxesCombo` / `InitGamepadList` / `menucommand_PcCycleGamepad`, `SwitchToNextGenContent`, all 8 `Wait*Process`/`QuitToMansionProcess`/`UpdateDisplayProcess`, all boolean predicates + 22 ICF constant-return helpers, and all 3 retail dispatch tables `s_menuCommandTable[55]` `0x00f16600`, `s_menuProcessTable[15]` `0x00f166dc`, `s_booleanFunctionTable[70]` `0x00f16718`)
- **Tier 2 — FX, Particles, Lights & Post-Processing (`0 B` remaining — 100% COMPLETE, 13/13 DONE)**:
  - **Batch 6 (Weather, Object FX, Wet/Dirty & Game 3D Lighting — `0 B` remaining — COMPLETE, 4/4 DONE, retail-verified)**:
    47. ~~`game/weather.obj` (`390 B`)~~ `[DONE]` (`src/game/weather.{h,cpp}` — all 3 PDB functions `0x0046f3d0..0x0046f561`: `Weather_GetHeight` 40×40×8×8 heightmap grid with terrain world offset & `-32767` sentinel, ICF `Weather_GetHeight_Drawn`/`Weather_GetHeight_DrawnShort` across 8 active drawn `StreamUnit`s)
    48. ~~`game/Objects/objectFx.obj` (`1,566 B`)~~ `[DONE]` (`src/game/Objects/objectFx.{h,cpp}` — all 13 PDB functions `0x00531090..0x0053171a`: `ModeAndType`, `OBJ_LatentEffectsInit`, `OBJ_AddLatentEffect`, `OBJ_TriggerLatentEffect`, `OBJ_CheckLatentEffects`, `OBJ_FadeOut`, `OBJ_StartLighting`, `OBJ_StartBurnFX`, `OBJ_EndLighting`, `OBJ_TriggerHitReactionEffects`, `OBJ_StartBurning`, `OBJ_EndBurning`, `OBJ_BurningTrans`)
    49. ~~`game/fxWetDirty.obj` (`4,511 B`)~~ `[DONE]` (`src/game/fxWetDirty.{h,cpp}` — all 10 PDB functions `0x0044bd90..0x0044cf65`: `FX_EndWetDirty`, `FX_Add_Dirt`, `FX_WetDirtyBuildVirtualTransforms`, `FX_WetDirtyDraw`, `FX_StartWetDirty`, `FX_Pick_DripPoint`, `FX_Update_WetDirty`, `FX_WetDirty_Make_Wet`, `FX_Process_WetDirty`, `FX_Increase_Dirty`, exact PDB `FXWetDirty` `0x28` at `0x0107f650`)
    50. ~~`game/Light3d.obj` (`8,347 B`)~~ `[DONE]` (`src/game/Light3d.{h,cpp}` — all 20 PDB functions `0x004598e0..0x0045b98c`: `LIGHT_InitDynamicLights`, `LIGHT_KillDynamicLightInstanceFadeoutWithGroup`/`Fadeout`, `LIGHT_SetDynamicLightPosition`/`ColorAndRadius`/`FadeTimes`, `LIGHT_SetLightTable`/`Instance`, `LIGHT_RelocateDynamicLights`, `updatecoeffs` SH band accumulator, `LIGHT_Find`, `LIGHT_AddLightResource`, `LIGHT_CalcShadowPositions`, `LIGHT_UpdateDynamicLightPositions`, `LIGHT_CreateDynamicLight`, `LIGHT_KillDynamicLightWithID`/`AllDynamicLightsWithGroup`/`AllDynamicLights`, `LIGHT_IrradianceLightSetup` full 9-band SH + Ramamoorthi 4×4 matrix builder, exact PDB `LightInstance` `0x64` at `0x010e4c60`)
  - **Batch 7 (Full-Screen Post-Processing `cdcRender/pc/fsfx` — `0 B` remaining — COMPLETE, 7/7 DONE, retail-verified)**:
    51. ~~`cdcRender/pc/fsfx/PCBloomEffect.obj` (`1,013 B`)~~ `[DONE]` (`src/cdc/runtime/cdcRender/pc/fsfx/PCBloomEffect.{h,cpp}` + `PCRenderEffect.h` + `RenderFSEffect.h` — all 8 retail procs `0x00616db0..0x006171ab`: `PCEffectManager::DrawQuad` 10-arg forwarder, `PCBloomEffect::{AddDrawable,AddParameters,EndFrame,BeginScene,PCBloomEffect,~PCBloomEffect,EndScene}` with exact `0x28` layout, alpha-mask pass `0x400`, half-res copy/blur/additive composite)
    52. ~~`cdcRender/pc/fsfx/PCFinishEffect.obj` (`1,015 B`)~~ `[DONE]` (`src/cdc/runtime/cdcRender/pc/fsfx/PCFinishEffect.{h,cpp}` — all 5 PDB procs `0x0061a110..0x0061a4fb`: `PCFinishEffect::{PCFinishEffect,AddParameters,BeginScene,EndScene}` with exact `0xa20` layout, 9×256 LUT blending + identity LUT fallback, `ColorConvertTexture`, `Blur`, additive composite)
    53. ~~`cdcRender/pc/fsfx/PCNoiseEffect.obj` (`1,408 B`)~~ `[DONE]` (`src/cdc/runtime/cdcRender/pc/fsfx/PCNoiseEffect.{h,cpp}` — all 5 PDB procs `0x0061a500..0x0061aaa7`: `PCNoiseEffect::{AddParameters,BeginScene,EndScene,PCNoiseEffect,~PCNoiseEffect}` with exact `0x28` layout, 64×64 random-alpha `PCDeviceTexture` creation, 10×8 random-UV quad grid `DrawPrimitiveUP` FVF `0x144`; plus retail `PCRenderEffect::{BlendColor,BlendPalette}` `0x006171b0`/`0x00617280`)
    54. ~~`cdcRender/pc/fsfx/PCWaterEffect.obj` (`1,472 B`)~~ `[DONE]` (`src/cdc/runtime/cdcRender/pc/fsfx/PCWaterEffect.{h,cpp}` — all 7 PDB procs `0x0061aab0..0x0061b0af`: `PCWaterEffect::{AddDrawable,AddParameters,BeginScene,EndScene,UpdateTime,PCWaterEffect,~PCWaterEffect}` with exact `0x38` layout, water mask pass `0x800`, 17×17 sine-distorted UV mesh via `DrawIndexedPrimitiveUP` FVF `0x104`, blur & alpha-masked composite)
    55. ~~`cdcRender/pc/fsfx/PCFeedbackEffect.obj` (`1,754 B`)~~ `[DONE]` (`src/cdc/runtime/cdcRender/pc/fsfx/PCFeedbackEffect.{h,cpp}` — all 8 PDB procs `0x00619a00..0x0061a10d`: `PCFeedbackEffect::{PCFeedbackEffect,~PCFeedbackEffect,OnCreateDevice,OnDestroyDevice,AddParameters,EndFrame,BeginScene,EndScene}` with exact `0x44` dual-base layout, back-buffer darken quad, rotated/sheared/scaled triangle-strip feedback quad via `DrawPrimitiveUP` FVF `0x144`)
    56. ~~`cdcRender/pc/fsfx/PCColorDOFEffect.obj` (`3,481 B`)~~ `[DONE]` (`src/cdc/runtime/cdcRender/pc/fsfx/PCColorDOFEffect.{h,cpp}` — all 11 PDB procs `0x006171b0..0x00617f8c`: `PCRenderEffect::{BlendColor,BlendPalette}`, `PCColorDOFEffect::{AddParameters,BeginScene,EndFrame,PCColorDOFEffect,~PCColorDOFEffect,EndScene,PrepareDoFTexture}` with exact `0x1564` layout, 256×1 DOF curve texture upload, depth-pass `0x1000` render, `ColorConvertBackBuffer`/`ColorConvertTexture`, `PCPixelShaderTable` Z-DOF composite)
    57. ~~`cdcRender/pc/fsfx/PCEffectManager.obj` (`6,581 B`)~~ `[DONE]` (`src/cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.{h,cpp}` — all 24 PDB procs `0x00617f90..0x006199ff` + ICF `BeginFrame`: exact `0x60` layout, `PCEffectManager` ctor/dtor, `CreateBuffers`/`DestroyBuffers`/`Resize`, `BeginScene`/`EndScene`/`EndFrame` motion-blur, `AddDrawable`/`AddParameters`/`AddWaterParameters`/`DrawWaterEffect`/`PrepareDoFTexture`/`UpdateTime`, 4-tap `Gaussian3x3` & `DownSample` FVF `0x444`, `DrawQuad` & `DrawQuadNoSetup` FVF `0x244`, ring-buffered 3-LUT `ColorConvertTextureToTarget`/`ColorConvertTexture`/`ColorConvertBackBuffer`, and multi-level `Blur`)
  - **Batch 8 (FX & Particle Engine — `0 B` remaining — COMPLETE, 2/2 DONE)**:
    58. ~~`game/fxdraw.obj` (`23,082 B`)~~ `[DONE]` (`src/game/fxdraw.{h,cpp}` + `src/game/fx.h` PDB struct updates — all 29 PDB procs `0x004462b0..0x0044bd8a` retail-verified: `FX_LoadAverageColI`, `MATH3D_rand`/`RandFloat`, `FXDRAW_DrawGlowQuad`, `FXDRAW_DrawScreenPoly`, `PredatorUVConvertXY`, `FXDRAW_DrawSnow`, `FXDRAW_WaterFX`, `FXDRAW_Get_Rope_Edge_Points`, `FXDRAW_Add_Rope_Seg`, `FXDRAW_ZipLine`, `Interp`/`InterpGrapple`, `FXDRAW_ResetFSFX`/`DrawFSFX`/`RenderFSFX`, `TransformSplitInstanceVertices`, `FXDRAW_Lightning`, `FXDRAW_Draw_Particle_Ribbon`, `FXDRAW_DrawRain`, `FXDRAW_DrawRingPoints`, `FXDRAW_DrawMiniParticles`, `FXDRAW_Rope`, `TransformFromZAxis`, `CalcWorldToSplitPlaneTransform`, `FXDRAW_HalvePlaneGetRingPoints`, `FXDRAW_DrawRing2`, `FXDRAW_Grapple`, `FXDRAW_DrawRing`; exact PDB `static_assert` layouts for `DRAWVERTEX` `0x20`, `DRAWSPRITE` `0x14`, `ropeRenderInfo` `0x130`, `VertexPool` `0xc000`, `FXMiniParticle` `0x08`, `FXMiniParticleSystem` `0x30`, `_FXLightning` `0xc0`, `FXParticleGen` `0x130`, `_FXBlastringEffect` `0x120`, `_FXCutplane` `0x48`)
    59. ~~`game/fx.obj` (`67,179 B`)~~ `[DONE]` (`src/game/fx.{h,cpp}` — all 147 PDB procs `0x004357a0..0x004462b0` / PDB `0x00436ac0..0x004475cf` + `0x004702f0` retail-verified across Part 1 Procs 1–103 & Part 2 Procs 104–147: full PDB `static_assert` structs `_FX_PRIM` `0xc0`, `_FX_PRIM_MIDVALUES` `0x18`, `_FXRibbon` `0x44`, `FXGlowEffect` `0x80`, `FXMiniSystem` `0x24`, `_FXBurn` `0x34`, `_FXFlash` `0x38`, `_FXFlashLight` `0xb0`, `_WeatherPrim` `0x14`, `ObjectEffectData16` `0x08`, `_GenericFXObject` `0x34`, `FXParticleGenColorSize` `0x0c`, `_Generic{Flash,Fade,Ribbon,Glow,Lightning,Blastring,DynamicLight,Particle}Params`, plus full pool/prim/ribbon/weather/wind/soundstream/flash/glow/lightning/blastring/burn/minisystem/particle-gen/dynamic-light/footprint/water-ring/bubble/trail/fog/suck/effect-dispatch/relocate implementations)
- **Tier 3 — Game-side Drawing, Scene, Terrain, Shadows & PC D3D Glue (`0 B` remaining — **100% COMPLETE**, 33/33 DONE)**:
  - **Batch 9 (Drawables, Pipe3D, Shadow, Scene & Terrain — `0 B` remaining — COMPLETE, 7/7 DONE, retail-verified)**:
    60. ~~`game/Objects/drawgroupcontroller.obj` (`315 B`)~~ `[DONE]` (`src/game/drawgroupcontroller.{h,cpp}` — all 3 PDB procs `0x0052be00..0x0052bf3b` retail-verified: `DRAWGROUPCONTROLLER_ProcessDrawgroupIntroData`, `DRAWGROUPCONTROLLER_UnhideRandomDrawgroup` with SWAR popcount + retail LCG RNG + `INSTANCE_HideUnhideDrawGroup`, `DRAWGROUPCONTROLLER_ProcessDrawgroupData`)
    61. ~~`game/Scene/BGObjectDrawable.obj` (`573 B`)~~ `[DONE]` (`src/game/BGObjectDrawable.{h,cpp}` — all 13 PDB procs `0x005c0950..0x005c0bb1` retail-verified: exact 10-slot `cdc::IDrawable` vtable `0x00f065d8` & `BGObjectDrawable` `0x0c` layout `0x00f06600`, `OnEntityRelease`, `GetBoundingSphere`, `GetBoundingBox`, `GetLightingMode` `0x40`, `GetLightMask` `0x2`, `KillSCI`, `Draw` & `DrawShadow` with lazy `ShadowCasterInstance` creation & world matrix offset transform)
    62. ~~`game/Scene/InstanceDrawable.obj` (`2,592 B`)~~ `[DONE]` (`src/game/InstanceDrawable.{h,cpp}` — all 13 PDB procs `0x005c0bc0..0x005c1824` retail-verified: exact `InstanceDrawable` `0x1c` layout `0x00f0663c` with `cdc::Vector<cdc::Matrix>` skeleton cache, `ApplyDrawGroupMask`, `ComputeFadeAndLOD`, `CalcSkeletonMatrices` 256-bone bind-pose cache, `GetBoundingSphere`, `GetBoundingBox`, `GetLightingMode` `0x41`, `GetLightMask` `4`/`8`, `KillSCI`, `Draw`, `DrawShadow`)
    63. ~~`game/Pipe3d.obj` (`4,282 B`)~~ `[DONE]` (`src/game/Pipe3d.{h,cpp}` — all 8 PDB procs `0x00462a50..0x00463b3c` retail-verified: `PIPE3D_LabelInstanceListsInvisible`, `PIPE3D_InstanceShowObjectsWithStrName`, `PIPE3D_SetLODModel`, `PIPE3D_InstanceCalcOutcode`, `PIPE3D_CheckInstanceVisibility` with reflection & water-plane mirroring, `PIPE3D_InstanceListMarkVisible`, `PIPE3D_InstanceListMarkCostumesVisible`, `PIPE3D_InstanceListTransformAndDraw` with all fade modes `0..8`, `extraFadeMode` `0x10..0x17`, reflections & `FX_WetDirtyDraw`)
    64. ~~`game/shadow.obj` (`5,172 B`)~~ `[DONE]` (`src/game/shadow.{h,cpp}` — all 9 PDB procs `0x00465de0..0x0046724d` retail-verified: exact PDB `_ShadowData` `0x130` & `_ShadowTracker` `0x4d0` `static_assert` layouts, `MATH3D_SquareLengthCheckf`, `Shadow_Normalizef`, `ShadowCalcRotation`, `ShadowData_Reset`, `Shadow_Get_MaxMin` with Lara 8-bone table `0x00f15a3c`, `ShadowConversionMatrix`, `CreateShadow`, `ShadowInstance` across 16 `StreamUnit` light grids + dynamic lights + sun, `ShadowProcess`)
    65. ~~`game/Scene/Scene.obj` (`9,082 B`)~~ `[DONE]` (`src/game/Scene/Scene.{h,cpp}` — all 43 PDB procs `0x005c1ae0..0x005c3cb0` retail-verified: `SceneLayer::{Init,Destroy,SetEnabled,SetStreamMode,StreamUnitDataDumped,AddInstance,RemoveInstance,RelocateWorld,RelocateUnit,StreamOut,PreStreamIn,PostStreamIn,StreamUnitDataLoaded,Render,HookPortal,Update}`, `TerrainCallback::BeforeDrawTerrain`, `CellGroupUserData`, `CreatePointLight`, `CreateSpotLight`, `CreateNextGenLight`, `GetDistanceToLight`, `UpdateInstances`, `UpdateBGObjects`, `UpdateTranslations`, `UpdateStaticLights`, `UpdateDynamicLights`)
    66. ~~`game/terrain.obj` (`11,242 B`)~~ `[DONE]` (`src/game/terrain.{h,cpp}` — all 23 PDB procs `0x0046b3b0..0x0046e080` retail-verified: exact `RECT_PSX` `0x08` & `TerrainFSFXStackEntry` `0x30` `static_assert` layouts, `OLDCOLLIDE_PointInTriangle2D`/`f`, `TERRAIN_CommonRenderLevel`, `TERRAIN_RenderNoCullGroups`, `TERRAIN_GetUnitFog`, `TERRAIN_DrawUnitFSFX`, `TERRAIN_FSFXStack_{Init,Set_Primary,Remove,Adjust,Process,Relocate}`, `GetPlaneDist`, `TERRAIN_DrawUnits`, `TERRAIN_IntroduceInstances`, `TERRAIN_CalculateFogging`, `AddVertex`, `AddClippedTri`, `TERRAIN_GetClipRect`, `TERRAIN_DeterminePortals`, `TERRAIN_PrepareDraw` all 9 wind modes `0..8`, `TERRAIN_Process`)
  - **Batch 10 (PC RenderLayer, Transform, Image, VRAM & Shaders — `0 B` remaining — COMPLETE, 9/9 DONE, retail-verified)**:
    67. ~~`game/pc/vram.obj` (`1,248 B`)~~ `[DONE]` (`src/game/pc/vram.{h,cpp}` — all 19 PDB procs `0x004031b0..0x004036ba` retail-verified: `VRAM_InitVramBlockCache`, `VRAM_TPageIDLoaded`, `VRAM_UpdateObject`, `VRAM_UpdateUnit`, `TextureSection` `0x0c` `static_assert` layout & all `ResolveSection` overrides, `CreateTextureSection`)
    68. ~~`game/pc/image.obj` (`2,319 B`)~~ `[DONE]` (`src/game/pc/image.{h,cpp}` — all 9 PDB procs `0x00401000..0x0040194c` retail-verified: exact `PCImageHandle` `0x654` `static_assert` layout, `IMAGE_CreateImage`, `IMAGE_WriteImage`, `IMAGE_FreeImage`, `IMAGE_LoadImage`, `IMAGE_GetTPageID`, `IMAGE_DrawImageAlpha`, `IMAGE_GetSize`, `IMAGE_DrawImage`)
    69. ~~`game/pc/transform.obj` (`3,267 B`)~~ `[DONE]` (`src/game/pc/transform.{h,cpp}` — all 28 PDB procs `0x00402620..0x004031ae` retail-verified: `TRANS_SetProjectionDistance`, `TRANS_SetTransformMatrixf`/`SetStandardTransformMatrixf`, `TRANS_RotTransPersVectorf`, `TRANS_DisplaceMatrixf`, `TRANS_LoadAverageShort12`, `TRANS_TransToDrawVertex2D`/`2DV4f`, `TRANS_TransToDrawVertex`/`V4f`, `TRANS_RotMatrixZYXf`/`Zf`, `TRANS_ScaleMatrixf`, `TRANS_NormalizeMatrixf`, `TRANS_InvertTransformf`, `TRANS_BuildWeightedMatrix`, `TRANS_ApplyWeightedOffset`, `TRANS_LoadAveragef`)
    70. ~~`game/pc/cdcRenderLayer/RenderLayer.obj` (`6,130 B`)~~ `[DONE]` (`src/game/pc/RenderLayer.{h,cpp}` — all 47 PDB procs `0x00418510..0x0041a05a` retail-verified: `RenderVertex24` `0x18` / `LineVertex16` `0x10` / `PrimitiveBatch` `0x18` / `RenderViewportState` `0xc0` `static_assert` layouts, `cdcRenderLayer::{Create,Destroy,GetPCRD,GetDevice,GetDOFList,BeginFrame,EndFrame,D3D_BeginScene,D3D_EndScene,G2_SetBGColor,G2_SetFog,G2_SetGlobalAmbient,GetVertexColorModulation,G2_SetVertexColorModulation,DRAW_DrawTriangles2DForceSort,DRAW_DrawQuads2DForceSort,DRAW_DrawTriangles,DRAW_DrawQuads,DRAW_DrawLines,DRAW_PrepareObjectForDraw,DRAW_ReleaseObject,DRAW_PrepareAreaForDraw,DRAW_ReleaseArea,SetupViewport,RenderReflectionBuffer}`, plus `DrawFlagsToPolyFlags`, `ProcessDrawVertex2D`/`3D`, `ProcessLineVertex3D`, `KickPrimitiveBatch`/`List`, `BuildTextureListFromData`, `BuildShaderLibListFromResourceIDs`, `BuildRMIFromData`, `ReflectMatrix`)
    71–75. ~~`game/pc/shaders/{Terrain,boneshader,dofshader,g_pCCPixelShader,g_pDTCPixelShader,lineshader}.obj`~~ `[DONE]` (`src/game/pc/shaders/{boneshader,dofshader,lineshader,g_pCCPixelShader,g_pDTCPixelShader,Terrain}.{h,cpp}` — all 6 precompiled D3D9 shader objs verified against retail `trl.exe` & `tr7.pdb` (`stream=65535`, zero C++ procs): `boneshader` `vs_1_1` `0x0041a410` `168 B`, `dofshader` `vs_1_1` `0x0041a4c0` `184 B`, `lineshader` `vs_1_1` `0x0041a580` `140 B`, `g_pCCPixelShader` `ps_1_1` `0x0041a610` `84 B`, `g_pDTCPixelShader` `ps_1_1` `0x0041a670` `48 B`, and `Terrain` `NxShader_Terrain` `.shad` `0x01399000` `437,032 B` (`0x6ab28`, 1024-entry shader table with `NxShaderTerrainHeader` `0x08` `static_assert`))
  - **Batch 11 (Game PC D3D Glue — `0 B` remaining — COMPLETE, 9/9 DONE, retail-verified)**:
    76. ~~`game/pc/D3D/isse.obj` (`275 B` ASM)~~ `[DONE]` (`src/game/pc/D3D/isse.{h,cpp}` — both retail SSE/MMX assembly routines verified `0x0041a2f0..0x0041a402` / PDB `0x004192a0..0x004193b2`: `TRANS_MulMatrix4f_ISSE` row-major 4×4 matrix multiply, `WriteTerrainIndices_ISSE` offset-adding 16-bit index writer returning advanced `dst`)
    77. ~~`game/pc/D3D/RenderRA.obj` (`934 B`)~~ `[DONE]` (`src/game/pc/D3D/RenderRA.{h,cpp}` — all 11 PDB procs `0x0040c590..0x0040c987` retail-verified: `RenderG2_FrameRate` enum & `RenderG2MotionBlurState` `0x18` `static_assert`, `RenderG2_SetBGColor`, `RenderG2_SetFog`, `RenderG2_SetWideScreen`, `RenderG2_IsWideScreenEnabled`, `RenderG2_BeginScene`, `RenderG2_MotionBlur`, `RenderG2_SaveMotionBlur`, `RenderG2_RestoreMotionBlur`, `RenderG2_SetGlobalAmbient`, `RenderG2_SetVertexColorModulation`, `RenderG2_EndScene`)
    78. ~~`game/pc/D3D/d3dtextr.obj` (`3,343 B`)~~ `[DONE]` (`src/game/pc/D3D/d3dtextr.{h,cpp}` — all 24 PDB procs `0x0040e0d0..0x0040ee96` retail-verified: exact PDB `TextureLockInfo` `0x0c` & `TextureD3D` `0x18` (`1280` slots at `0x00ffa668`) `static_assert` layouts, `D3DTEX_{GetTextureInfo,LockTexture,UnLockTexture,ClearUsedFlag,UpdateSpecialTexture,GetCDCTexture,FlushStateCache,SetColorWrite,UpdateGlobalColorWrite,SetAlphaTestEnable,UpdateGlobalAlphaTestEnable,SetTPageStateCached,Init,ReleaseAll,Shutdown}`, `SKUTEX_{GetRefCount,IncRefCount,DecRefCount,AllocateTextureSlot,AllocateTexture,UploadPartialTexture,WritePixels,FreeTexture}` with both 32-bit `0x50ff00fe` RLE & 7-bit packed RLE decoders and all 9 blend modes)
    79. ~~`game/pc/D3D/pcbgobject.obj` (`3,996 B`)~~ `[DONE]` (`src/game/pc/D3D/pcbgobject.{h,cpp}` — all 8 PDB procs `0x004125a0..0x00413559` retail-verified: exact PDB `PCBGLightInfo` `0x20`, `BGObjectStripInfo` `0x1c`, `PcBgoVertex12` `0x0c`, `BONEVERTEX` `0x18`, `BGObject` `0x60`, `BGInstance` `0xf0` `static_assert` layouts, `CullBGInstanceShadows`, `CullBGInstanceLights`, `SetupBGInstanceLights`, `BGOBJECT_Draw` with frustum culling, 3-level LOD, shadow & 6-light setup, sphere/eye-reflected env-map UVs, wind-displaced vertex transform, and `WriteTerrainIndices_ISSE` strip submission)
    80. ~~`game/pc/D3D/d3dfxdraw.obj` (`5,642 B`)~~ `[DONE]` (`src/game/pc/D3D/d3dfxdraw.{h,cpp}` — all 12 PDB procs `0x00406b40..0x0040818f` + ICF `FXDRAW_DrawSun` `0x004dee60` retail-verified: `FXDRAW_InitSun`, `FXDRAW_DrawSun`, `PredatorUVConvertXY`, `PredatorUVConvert`, `DRAW_FXDrawList` full 3D poly/billboard/ribbon/line pass + 2D sprite/motion-trail/water-reflection/rotated/predator pass with exact blend-mode switch, `FXDRAW_DrawModelParticles` frustum culling, Euler/pivot transform, irradiance lighting & NextGen `ModelDrawable` entity submission)
    81. ~~`game/pc/D3D/d3dshadow.obj` (`5,854 B`)~~ `[DONE]` (`src/game/pc/D3D/d3dshadow.{h,cpp}` — all 12 PDB procs `0x0040c990..0x0040e0c9` retail-verified: exact PDB `TerrainRenderVertex` `0x14`, `TerrainVMORenderVertex` `0x24`, `TerrainTextureStripInfo` `0x2c`, `SHADOWVERTEX` `0x20`, `CpuShadowVertex` `0x2c`, `BGObjectShadow` `0x0c`, `ShadowSphere` `0x10` `static_assert` layouts, `TransformTerrainVertices_shadow_x87`, `TransformVMOVertices_shadow_x87`, `TransformBoneVerticesShadow`, `ShadowInstanceDraw`, `ShadowToBoneVert`, `ProcessShadowStrip`, `ShadowTerrainDraw`, `D3DShadow_{ResetShadowLists,AddTerrainStrip,AddBgInstance}`, `ShadowBGObjectDraw`, `Shadow_Draw(_ShadowTracker*)`)
    82. ~~`game/pc/D3D/d3dterrain.obj` (`8,294 B`)~~ `[DONE]` (`src/game/pc/D3D/d3dterrain.{h,cpp}` — all 30 PDB procs `0x0040a520..0x0040c587` retail-verified: exact PDB `XboxPcMaterialStripList` `0x14`, `TerrainGroup` `0xb0`, `TerrainDrawable` `0x30`, `HashList<TerrainDrawable>` `0x0c` `static_assert` layouts & all 4 D3D9 vertex declarations, `CreateVertexShaderFlags`, `CreateVertexShaderFlagsDOF`, `D3D_ActivateLights`, `SetupVMOPalette`, `ClearTerrainGroupLists`, `DrawTerrainStrip`, `TerrainDrawable::{TerrainDrawable,InitAddToRenderList,Draw,Compare}`, `BuildLightList`, `DRAW_PrepareAreaForDraw`, `DRAW_ReleaseArea`, `D3DTERRAIN_{Init,Shutdown,ResetHash}`, `HashList<TerrainDrawable>::Insert`, `FinishUpTerrainGroup`, `SetupShadowInfo`, `DrawOctreeSphereNoClip`, `DrawOctreeSphere`, `DRAW_DrawTerrainGroup`)
    83. ~~`game/pc/D3D/d3dinstance.obj` (`9,411 B`)~~ `[DONE]` (`src/game/pc/D3D/d3dinstance.{h,cpp}` — all 8 live retail procs `0x004081c0..0x0040a512` retail-verified: exact `D3DModelVertex16` `0x10`, `D3DModelStripInfo` `0x14`, `D3DModelSegment` `0x40` `static_assert` layouts, `TransformBoneVerticesLightSrcColor`, `TransformBoneVerticesLightSrcColor_ISSE`, `DRAW_ReleaseObject`, `DRAW_PrepareObjectForDraw`, `D3DINSTANCE_Init`, `D3DINSTANCE_Shutdown`, `InstanceDraw` full SH lighting, 8-mode fade color expansion, predator/sphere/eye-reflection UVs, two-pass shared & per-strip VB submission, Z-sort calculation, and `DRAW_DrawInstance` reflection/UI view matrices, irradiance light sampling & Lara camera z-bias)
    84. ~~`game/pc/D3D/rnd_d3d.obj` (`15,189 B`)~~ `[DONE]` (`src/game/pc/D3D/rnd_d3d.{h,cpp}` — all PrevGen D3D9 renderer procs `0x00413560..0x00415e88` retail-verified: exact `D3DTransientHeap` `0x0c`, `D3DDrawableList` `0x10`, `SimpleDrawable` `0x30`, `ShadowDrawable` `0x30`, `SimpleDrawableHashList` `0x0c` `static_assert` layouts & all 3 D3D9 vertex declarations `0x00f12744`/`0x00f12764`/`0x00f12784`, `SimpleDrawable::{InitAddToRenderList,Draw,Compare}`, `ShadowDrawable::{~ShadowDrawable,Draw}`, `SimpleDrawableHashList::Insert`, `D3D_{SetTextureScroll,InitTextureScroll,PreInit,FinalRelease,IsSuspended,Init,Shutdown,SetBGColor,SetFog,SetLightOffset,SetBendConstants,CreateBackbufferCopy,TPageIDZSorted,SetIndicesPtr,GetVB,GetShadowVB,ReturnShadowVBVertices,GetLineVB,PrevGen_Init,BeginScene,GetShadowModelIndicesPtr,GetShadowProjectionIndicesPtr,GetIndicesPtrForPass,GetIndicesPtr,GetHUDIndicesPtr,PrevGen_Shutdown,ActivateMatrix,RestoreStateAfterFSFX,PrevGen_EndScene,EndScene,AllocateShadow}`, `DetermineRenderPass`, `GetDrawListByTpageId`, `GetFrameHeap`, `GetIndexPool`, plus `mainvm.cpp` `extern "C"` wrappers)
  - **Batch 12 (`cdcScene` Spatial Scene Graph — `0 B` remaining — COMPLETE, 8/8 DONE, retail-verified)**:
    85. ~~`cdc/runtime/cdcScene/CookedBSP.obj` (`92 B`)~~ `[DONE — Batch 12A]` (`src/cdc/runtime/cdcScene/CookedBSP.{h,cpp}` — all 3 retail procs `0x00ece650..0x00ece71d` verified: `CookedBSP::CookedBSP`, `CookedBSP::Init` index-to-pointer relocation, `cdc::GetCellFromPoint`, exact PDB `CookedBSP::Node` `0x30` & `CookedBSP` `0x08` `static_assert` layouts)
    86. ~~`cdc/runtime/cdcScene/SceneManager.obj` (`388 B`)~~ `[DONE — Batch 12A]` (`src/cdc/runtime/cdcScene/SceneManager.{h,cpp}` — all retail procs `0x00ed6e50..0x00ed7485` verified: `SceneId::{operator==,operator<}` with `(-1,-1)` unnamed sentinel, `SceneManager::{Create,Destroy,CreateScene}`, `ScenePrivate::RemoveScene`, exact PDB `SceneId` `0x08` & `SceneManager` `0x01` `static_assert` layouts)
    87. ~~`cdc/runtime/cdcScene/SceneCellGroup.obj` (`796 B`)~~ `[DONE — Batch 12A]` (`src/cdc/runtime/cdcScene/SceneCellGroup.{h,cpp}` — all 13 retail procs `0x00ed6af0..0x00ed6e47` verified: exact 12-slot `ISceneCellGroup` vtable `0x00f09464` & `SceneCellGroup` `0xd0` `static_assert` layout, `SceneCellGroup` ctor with default cell-group singleton `0x01392de0..0x01392df4` & `"Default CellGroup"`/`"CellGroup"` names, `~SceneCellGroup`, `Release`, `GetScene`, `GetNumCells`, `GetCell`, `Translate`, `GetTranslation`, `IsDefaultCellGroup`, `SetUserData`/`GetUserData`, `SetName`/`GetName`)
    88. ~~`cdc/runtime/cdcScene/SceneCellContainer.obj` (`3,248 B`)~~ `[DONE — Batch 12A]` (`src/cdc/runtime/cdcScene/SceneCellContainer.{h,cpp}` + `CullingVolume.h` — all retail procs `0x00ed6280..0x00ed6acc` verified: exact PDB `CullingSphere`/`CullingCone`/`CullingCapsule`/`CullingBox`/`CullingPlane`/`CullingMultiVolume` `0x70`, `TransformedBox` `0x40`, `SceneCellContainer` `0x14` `static_assert` layouts, `Init`/`Uninit`, `GetCellFromPoint`, `TraverseNodeUsingSphere`, `TraverseNodeUsingCone`, `TransformedBox::{TransformedBox,GetMinMax}`, `TraverseNodeUsingBox`, `ProcessLight` + `LightCellReceiver`, `ProcessEntity` + `EntityCellReceiver`)
    89. ~~`cdc/runtime/cdcScene/Entity.obj` (`2,287 B`)~~ `[DONE — Batch 12B]` (`src/cdc/runtime/cdcScene/Entity.{h,cpp}` + shared `IDrawable.h` — all retail procs `0x00ece720..0x00ecf225` verified: exact 14-slot `ISceneEntity` vtable `0x00f09148` & `SceneEntity` `0x130` `static_assert` layout, `CullingSphere::Transform`, `CullingCone/Capsule::Transform`, `CullingBox::Translate`, `CullingMultiVolume::{CullingMultiVolume,SetEverything,SetSphere,SetBox,Transform,Translate}`, `SceneEntity::{SceneEntity,~SceneEntity,SetMatrix,GetMatrix,SetDrawable,GetDrawable,Update,SetMoveState,GetMoveState,SetEnabled,IsEnabled,SetCell,GetScene,GetCellsContainingEntity,Release,Translate,RemoveDrawableCell,RemoveStaticLight,PrepareEntityForFrame,UpdateData}`)
    90. ~~`cdc/runtime/cdcScene/Light.obj` (`3,016 B`)~~ `[DONE — Batch 12B]` (`src/cdc/runtime/cdcScene/Light.{h,cpp}` — all retail procs `0x00ecf230..0x00ed038a` verified: exact `ISceneLight` & `SceneLight` `0x240` dual-base `static_assert` layout, `CullingCone/Capsule::Set`, `CullingMultiVolume::{SetCone,SetCapsule}`, `CullingPolytope::~CullingPolytope`, `Intersects` overloads, `SceneLight::{SceneLight,~SceneLight,SetMatrix,SetMoveState,SetEnabled,SetCell,SetRange,SetLightMask,SetOnlyAffectsCurrentCell,GetCellsContainingLight,Translate,PrepareLightForFrame,CreateShadowVolume,FindDynamicEntities,RemoveLightCell,RemoveStaticEntity,GenerateFrustumFromPortal,UpdateData}`)
    91. ~~`cdc/runtime/cdcScene/Scene.obj` (`4,120 B`)~~ `[DONE — Batch 12B]` (`src/cdc/runtime/cdcScene/Scene.{h,cpp}` — all retail procs `0x00ed0390..0x00ed1728` verified: exact 21-slot `IScene` vtable `0x00f092d0`, `RenderViewport` `0xc0`, `LightInfo` `0xb0`, `Scene` `0x6550` `static_assert` layouts, `Scene::{Scene,~Scene,Release,Render,CreateCellGroup,GetNumCellGroups,GetCellGroup,CreateEntity,CreateLight,CreateProjector,SetTerrainCallback,GetTerrainCallback,GetGlobalLightMask,SetGlobalLightMask,SetBSPProcessingEnabled,IsBSPProcessingEnabled,SetCameraCell,UpdateAllEntities,Translate,FlushStaticLightData,SetUserData,GetUserData,UpdateEntity,UpdateLight,RemoveCellGroup,RemoveEntity,RemoveLight}`)
    92. ~~`cdc/runtime/cdcScene/SceneCell.obj` (`16,367 B`)~~ `[DONE — Batch 12C]` (`src/cdc/runtime/cdcScene/SceneCell.{h,cpp}` + `CullingVolume.h` + `Scene.h` — all retail procs `0x00ed1730..0x00ed6278` verified: exact `IRenderTerrain` vtable, `TerrainOctreeNode` `0x10`, `CellTerrainData` `0x10`, `CellPortalData` `0x50`, `CellDataHeader` `0x1c`, `CellData` `0x2c`, `IScenePortal` `0x00f093c4`, `SceneDynamicPortal` `0xd0`, `ISceneCell` `0x00f09394`, `CullingAABB` `0x20`, `SceneCell::Node` `0x30`, `TerrainGroup` `0x18`, `StaticLightFrustums` `0x10`, `DynamicDrawNodeData` `0x38`, `StaticDrawNodeData` `0x260`, `SceneCell` `0xb0` `static_assert` layouts, `CullingFrustum::ClipByPortal`, AABB/Frustum/Polytope/MultiVolume `Intersects`, `SceneDynamicPortal` lifecycle, `SceneCell::{SceneCell,~SceneCell,GetCellGroup,AddCellData,RemoveCellData,SetOwnsCellData,CreateDynamicPortal,GetNumDynamicPortals,GetDynamicPortal,SetUserData,GetUserData,SetName,GetName,Translate,AddEntity,RemoveEntity,AddStaticEntity,AddLight,RemoveLight,AddStaticLightToTerrain,AddStaticLightToTerrainNode,RemoveStaticLightFromTerrain,CreateTerrainNodes,RemovePortal,FlushStaticLightData,FindDynamicEntitiesForLight,TraverseForView,TraverseForLight,TraverseForStaticLight,DrawCellData,DrawNode}`)
- **Tier 4 — Low-level `cdcRender` / Direct3D9 Backend Remainder (`159,402 B` remaining — 0/48 DONE, 48/48 `[STUB / SCAFFOLDING]` + `PCDeviceManager.obj` `[PARTIAL]`)**:
  - **Batch 13 (`cdcRender` Buffers, Pools, Allocators, Shaders & StateManager — `30,275 B`, 28 modules)** `[STUB / SCAFFOLDING]`
  - **Batch 14 (`cdcRender` Textures, Materials, Projected/Shadow/Water & ConfigDialog — `39,574 B`, 12 modules)** `[STUB / SCAFFOLDING]`
  - **Batch 15 (`cdcRender` Culling, Debug, Light/Model/Terrain/Scene/Device Core — `89,553 B`, 15 modules)** `[STUB / SCAFFOLDING]`

#### Supporting Runtime, Audio, Input & Platform (`130,323 B` combined — Lower Modding Priority)
- **Audio & Music (`59,233 B`, 21 objs)**: `game/pc/snd/MultiplexStream.obj` (`7,459 B`), `game/sound/dynsfx.obj` (`7,033 B`), `game/sound/PhysicsSound.obj` (`6,314 B`), `game/sound/sfxprog.obj` (`4,694 B`), `game/sound/music/{musscript,musmidi,musbank,musplay}.obj` (`16,727 B`), `cdcSound` (`7,618 B`: `revmodel.obj`, `snd.obj`, `deADPCM.obj`, `comb.obj`, `allpass.obj`), plus 9 smaller `game/sound/*.obj` (`9,388 B`)
- **Input & Rumble (`27,594 B`)**: `game/input/{InputRemapDevice,InputActionMapper,InputSystem,input}.obj` (`14,634 B`), `game/padshock/padshock.obj` (`4,320 B`), `game/pc/D3D/inpsku.obj` (`8,640 B`, `[PARTIAL — pcinput.cpp]`)
- **Core `cdcSys` / `cdcMath` / `cdcFile` & Misc (`21,170 B`)**: `cdcMath.obj` (`9,813 B`), `cdcSys/{Heap,Trace,WinHeap,RCObject,CRCCheck,Random,Assert}.obj` (`6,220 B`), `cdcFile/{MSFileSystem,MSDebugFiles,MSFileSources,DebugFileSystem}.obj` (`4,013 B`), `game/pc/FailAbort.obj` (`1,053 B`), `game/local/localstr.obj` (`411 B`), ~~`game/List.obj` (`199 B`)~~ `[DONE — Batch 3]`, `game/pc/psxmath.obj` (`160 B`), `game/MultiFileSystem.obj` (`48 B`)
- **Partial Camera Remainder**: `game/Camera/Camera.obj` (`22,127 B`, `[PARTIAL — remaining mode/update helpers in src/game/camera/camera.cpp]`)
