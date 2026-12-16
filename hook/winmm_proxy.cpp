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
#include <cstdlib>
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
int g_maxTier = 17;
int g_skipTier = 0;

static bool IsTierEnabled(int tier)
{
    return tier <= g_maxTier && tier != g_skipTier;
}

static void ReadTierEnvOverrides()
{
    char buf[32] = {};
    if (GetEnvironmentVariableA("TRL_MAX_TIER", buf, sizeof(buf)) > 0) {
        g_maxTier = std::atoi(buf);
        HookLog("ENV override: TRL_MAX_TIER=%d", g_maxTier);
    }
    if (GetEnvironmentVariableA("TRL_SKIP_TIER", buf, sizeof(buf)) > 0) {
        g_skipTier = std::atoi(buf);
        HookLog("ENV override: TRL_SKIP_TIER=%d", g_skipTier);
    }
}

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

    ReadTierEnvOverrides();

    if (IsTierEnabled(1))  HooksTier1_Install();
    if (IsTierEnabled(2))  HooksTier2_Install();
    if (IsTierEnabled(3))  HooksTier3_Install();
    if (IsTierEnabled(4))  HooksTier4_Install();
    if (IsTierEnabled(5))  HooksTier5_Install();
    if (IsTierEnabled(6))  HooksTier6_Install();
    if (IsTierEnabled(7))  HooksTier7_Install();
    if (IsTierEnabled(8))  HooksTier8_Install();
    if (IsTierEnabled(9))  HooksTier9_Install();
    if (IsTierEnabled(10)) HooksTier10_Install();
    if (IsTierEnabled(11)) HooksTier11_Install();
    if (IsTierEnabled(12)) HooksTier12_Install();
    if (IsTierEnabled(13)) HooksTier13_Install();
    if (IsTierEnabled(14)) HooksTier14_Install();
    if (IsTierEnabled(15)) HooksTier15_Install();
    if (IsTierEnabled(16)) HooksTier16_Install();
    if (IsTierEnabled(17)) HooksTier17_Install();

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
            if (IsTierEnabled(1))  HooksTier1_LogSummary();
            if (IsTierEnabled(2))  HooksTier2_LogSummary();
            if (IsTierEnabled(3))  HooksTier3_LogSummary();
            if (IsTierEnabled(4))  HooksTier4_LogSummary();
            if (IsTierEnabled(5))  HooksTier5_LogSummary();
            if (IsTierEnabled(6))  HooksTier6_LogSummary();
            if (IsTierEnabled(7))  HooksTier7_LogSummary();
            if (IsTierEnabled(8))  HooksTier8_LogSummary();
            if (IsTierEnabled(9))  HooksTier9_LogSummary();
            if (IsTierEnabled(10)) HooksTier10_LogSummary();
            if (IsTierEnabled(11)) HooksTier11_LogSummary();
            if (IsTierEnabled(12)) HooksTier12_LogSummary();
            if (IsTierEnabled(13)) HooksTier13_LogSummary();
            if (IsTierEnabled(14)) HooksTier14_LogSummary();
            if (IsTierEnabled(15)) HooksTier15_LogSummary();
            if (IsTierEnabled(16)) HooksTier16_LogSummary();
            if (IsTierEnabled(17)) HooksTier17_LogSummary();
            if (lpvReserved == nullptr) {
                if (IsTierEnabled(17)) HooksTier17_Remove();
                if (IsTierEnabled(16)) HooksTier16_Remove();
                if (IsTierEnabled(15)) HooksTier15_Remove();
                if (IsTierEnabled(14)) HooksTier14_Remove();
                if (IsTierEnabled(13)) HooksTier13_Remove();
                if (IsTierEnabled(12)) HooksTier12_Remove();
                if (IsTierEnabled(11)) HooksTier11_Remove();
                if (IsTierEnabled(10)) HooksTier10_Remove();
                if (IsTierEnabled(9))  HooksTier9_Remove();
                if (IsTierEnabled(8))  HooksTier8_Remove();
                if (IsTierEnabled(7))  HooksTier7_Remove();
                if (IsTierEnabled(6))  HooksTier6_Remove();
                if (IsTierEnabled(5))  HooksTier5_Remove();
                if (IsTierEnabled(4))  HooksTier4_Remove();
                if (IsTierEnabled(3))  HooksTier3_Remove();
                if (IsTierEnabled(2))  HooksTier2_Remove();
                if (IsTierEnabled(1))  HooksTier1_Remove();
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
