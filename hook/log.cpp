#include "log.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace {

CRITICAL_SECTION g_logLock;
volatile LONG g_logInitState = 0; // 0 = uninit, 1 = initing, 2 = ready
FILE* g_logFile = nullptr;
DWORD g_startTick = 0;

void BuildLogPath(HMODULE selfModule, char* outPath, size_t outSize)
{
    char modulePath[MAX_PATH];
    DWORD len = GetModuleFileNameA(selfModule, modulePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        std::snprintf(outPath, outSize, "trl_hook.log");
        return;
    }

    char* lastSlash = std::strrchr(modulePath, '\\');
    char* lastFwd = std::strrchr(modulePath, '/');
    char* sep = (lastFwd && (!lastSlash || lastFwd > lastSlash)) ? lastFwd : lastSlash;
    if (sep != nullptr) {
        *(sep + 1) = '\0';
        std::snprintf(outPath, outSize, "%strl_hook.log", modulePath);
    } else {
        std::snprintf(outPath, outSize, "trl_hook.log");
    }
}

} // namespace

void HookLog_Init(HMODULE selfModule)
{
    LONG prev = InterlockedCompareExchange(&g_logInitState, 1, 0);
    if (prev != 0) {
        while (g_logInitState == 1) {
            Sleep(0);
        }
        return;
    }

    InitializeCriticalSection(&g_logLock);
    g_startTick = GetTickCount();

    char logPath[MAX_PATH];
    BuildLogPath(selfModule, logPath, sizeof(logPath));
    g_logFile = std::fopen(logPath, "w");

    InterlockedExchange(&g_logInitState, 2);

    HookLog("============================================================");
    HookLog("trl_hook_dll initialized (PID=%lu, imageBase=0x%08lX)",
            static_cast<unsigned long>(GetCurrentProcessId()),
            static_cast<unsigned long>(reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr))));
    HookLog("Log path: %s", logPath);
}

void HookLog_Shutdown()
{
    if (g_logInitState != 2) {
        return;
    }

    EnterCriticalSection(&g_logLock);
    if (g_logFile != nullptr) {
        std::fflush(g_logFile);
        std::fclose(g_logFile);
        g_logFile = nullptr;
    }
    LeaveCriticalSection(&g_logLock);
}

void HookLog(const char* fmt, ...)
{
    if (g_logInitState != 2) {
        return;
    }

    char msg[1024];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    const DWORD elapsedMs = GetTickCount() - g_startTick;
    const DWORD tid = GetCurrentThreadId();

    EnterCriticalSection(&g_logLock);
    if (g_logFile != nullptr) {
        std::fprintf(g_logFile, "[+%08lu ms][T:%04lu] %s\n",
                     static_cast<unsigned long>(elapsedMs),
                     static_cast<unsigned long>(tid),
                     msg);
        std::fflush(g_logFile);
    }
    LeaveCriticalSection(&g_logLock);
}
