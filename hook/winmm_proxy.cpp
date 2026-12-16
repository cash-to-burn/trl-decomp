#include "hooks_tier1.h"
#include "hooks_tier2_collision.h"
#include "hooks_tier3_multibody.h"
#include "hooks_tier4_sdk.h"
#include "hooks_tier5_render_player.h"
#include "hooks_tier6_shadow_d3d.h"
#include "hooks_tier7_d3d_world.h"
#include "hooks_tier8_terrain_fx_vram.h"
#include "hooks_tier9_light_weather_objfx_image.h"
#include "hooks_tier10_rnd_d3d.h"
#include "hooks_tier11_fxdraw_renderlayer.h"
#include "hooks_tier12_env_ui.h"
#include "hooks_tier13_ui_core.h"
#include "hooks_tier14_fsfx.h"
#include "hooks_tier15_gameplay.h"
#include "hooks_tier16_math_g2_spline_vm.h"
#include "hooks_tier17_player_camera_phys.h"
#include "log.h"

#include <cstdio>
#include <windows.h>

namespace {

constexpr int WINMM_EXPORT_COUNT = 194;

const char* const kWinmmExportNames[WINMM_EXPORT_COUNT] = {
#define WINMM_EXPORT(idx, name) #name,
#include "winmm_exports.inc"
#undef WINMM_EXPORT
};

HMODULE g_selfModule = nullptr;
HMODULE g_realWinmm = nullptr;
char g_realWinmmPath[MAX_PATH] = {};
int g_resolvedExports = 0;

volatile LONG g_winmmLoadState = 0; // 0 = uninit, 1 = loading, 2 = loaded
volatile LONG g_hookInitState = 0;  // 0 = uninit, 1 = initing, 2 = installed

} // namespace

extern "C" {

FARPROC g_winmmRealProcs[WINMM_EXPORT_COUNT] __attribute__((used)) = {};

static void WinmmEnsureLoaded()
{
    LONG prev = InterlockedCompareExchange(&g_winmmLoadState, 1, 0);
    if (prev != 0) {
        while (g_winmmLoadState == 1) {
            Sleep(0);
        }
        return;
    }

    char sysDir[MAX_PATH];
    UINT len = GetSystemDirectoryA(sysDir, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        std::snprintf(g_realWinmmPath, sizeof(g_realWinmmPath), "%s\\winmm.dll", sysDir);
    } else {
        std::snprintf(g_realWinmmPath, sizeof(g_realWinmmPath), "C:\\Windows\\System32\\winmm.dll");
    }

    g_realWinmm = LoadLibraryA(g_realWinmmPath);
    if (g_realWinmm != nullptr) {
        int resolved = 0;
        for (int i = 0; i < WINMM_EXPORT_COUNT; ++i) {
            FARPROC proc = GetProcAddress(g_realWinmm, kWinmmExportNames[i]);
            g_winmmRealProcs[i] = proc;
            if (proc != nullptr) {
                ++resolved;
            }
        }
        g_resolvedExports = resolved;
    }

    InterlockedExchange(&g_winmmLoadState, 2);
}

static void HookSystem_InstallOnce()
{
    LONG prev = InterlockedCompareExchange(&g_hookInitState, 1, 0);
    if (prev != 0) {
        while (g_hookInitState == 1) {
            Sleep(0);
        }
        return;
    }

    HookLog_Init(g_selfModule);
    WinmmEnsureLoaded();

    if (g_realWinmm != nullptr) {
        HookLog("Loaded system winmm.dll: %s (base=0x%08lX, %d/%d exports forwarded)",
                g_realWinmmPath,
                static_cast<unsigned long>(reinterpret_cast<uintptr_t>(g_realWinmm)),
                g_resolvedExports,
                WINMM_EXPORT_COUNT);
    } else {
        HookLog("ERROR: Failed to load real system winmm.dll from %s (err=%lu)",
                g_realWinmmPath,
                static_cast<unsigned long>(GetLastError()));
    }

    HooksTier1_Install();
    HooksTier2_Install();
    HooksTier3_Install();
    HooksTier4_Install();
    HooksTier5_Install();
    HooksTier6_Install();
    HooksTier7_Install();
    HooksTier8_Install();
    HooksTier9_Install();
    HooksTier10_Install();
    HooksTier11_Install();
    HooksTier12_Install();
    HooksTier13_Install();
    HooksTier14_Install();
    HooksTier15_Install();
    HooksTier16_Install();
    HooksTier17_Install();

    InterlockedExchange(&g_hookInitState, 2);
}

FARPROC __stdcall WinmmResolveExport(int index) __attribute__((used));
FARPROC __stdcall WinmmResolveExport(int index)
{
    WinmmEnsureLoaded();
    HookSystem_InstallOnce();

    if (index < 0 || index >= WINMM_EXPORT_COUNT) {
        return nullptr;
    }
    return g_winmmRealProcs[index];
}

static DWORD WINAPI HookInitThreadProc(LPVOID /*param*/)
{
    HookSystem_InstallOnce();
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
    switch (fdwReason) {
    case DLL_PROCESS_ATTACH: {
        g_selfModule = hinstDLL;
        DisableThreadLibraryCalls(hinstDLL);
        HANDLE hThread = CreateThread(nullptr, 0, HookInitThreadProc, nullptr, 0, nullptr);
        if (hThread != nullptr) {
            CloseHandle(hThread);
        }
        break;
    }
    case DLL_PROCESS_DETACH:
        if (g_hookInitState == 2) {
            HooksTier1_LogSummary();
            HooksTier2_LogSummary();
            HooksTier3_LogSummary();
            HooksTier4_LogSummary();
            HooksTier5_LogSummary();
            HooksTier6_LogSummary();
            HooksTier7_LogSummary();
            HooksTier8_LogSummary();
            HooksTier9_LogSummary();
            HooksTier10_LogSummary();
            HooksTier11_LogSummary();
            HooksTier12_LogSummary();
            HooksTier13_LogSummary();
            HooksTier14_LogSummary();
            HooksTier15_LogSummary();
            HooksTier16_LogSummary();
            HooksTier17_LogSummary();
            if (lpvReserved == nullptr) {
                HooksTier17_Remove();
                HooksTier16_Remove();
                HooksTier15_Remove();
                HooksTier14_Remove();
                HooksTier13_Remove();
                HooksTier12_Remove();
                HooksTier11_Remove();
                HooksTier10_Remove();
                HooksTier9_Remove();
                HooksTier8_Remove();
                HooksTier7_Remove();
                HooksTier6_Remove();
                HooksTier5_Remove();
                HooksTier4_Remove();
                HooksTier3_Remove();
                HooksTier2_Remove();
                HooksTier1_Remove();
                if (g_realWinmm != nullptr) {
                    FreeLibrary(g_realWinmm);
                    g_realWinmm = nullptr;
                }
            }
            HookLog_Shutdown();
        }
        break;
    default:
        break;
    }
    return TRUE;
}

} // extern "C"

// Emit register- and stack-preserving forwarding thunks for all 194 winmm.dll exports.
#define TRL_STR_IMPL(x) #x
#define TRL_STR(x) TRL_STR_IMPL(x)

#define WINMM_EXPORT(idx, name)                                     \
    __asm__(                                                        \
        ".text\n"                                                   \
        ".p2align 4\n"                                              \
        ".globl _proxy_" #name "\n"                                 \
        ".def _proxy_" #name "; .scl 2; .type 32; .endef\n"         \
        "_proxy_" #name ":\n"                                       \
        "    movl _g_winmmRealProcs + " TRL_STR(idx) "*4, %eax\n"   \
        "    testl %eax, %eax\n"                                    \
        "    jz 1f\n"                                               \
        "    jmpl *%eax\n"                                          \
        "1:\n"                                                      \
        "    pushl %ecx\n"                                          \
        "    pushl %edx\n"                                          \
        "    pushl $" TRL_STR(idx) "\n"                             \
        "    call _WinmmResolveExport@4\n"                          \
        "    popl %edx\n"                                           \
        "    popl %ecx\n"                                           \
        "    testl %eax, %eax\n"                                    \
        "    jz 2f\n"                                               \
        "    jmpl *%eax\n"                                          \
        "2:\n"                                                      \
        "    xorl %eax, %eax\n"                                     \
        "    ret\n");

#include "winmm_exports.inc"

#undef WINMM_EXPORT
#undef TRL_STR
#undef TRL_STR_IMPL
