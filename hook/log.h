#ifndef TRL_HOOK_LOG_H
#define TRL_HOOK_LOG_H

#include <windows.h>

void HookLog_Init(HMODULE selfModule);
void HookLog_Shutdown();
void HookLog(const char* fmt, ...);

#endif // TRL_HOOK_LOG_H
