#include "cdc/runtime/cdcPlanner/PlanSys.h"

namespace cdc {

static constexpr int kMaxPlanLogs = 10;
static PlanLog* s_logs[kMaxPlanLogs] = {}; // 0x0117a420

// 0x005f56b0 (PDB: 0x005f8510)
void AddPlanLog(PlanLog* pLog)
{
    for (int i = 0; i < kMaxPlanLogs; ++i) {
        if (s_logs[i] == nullptr) {
            s_logs[i] = pLog;
            return;
        }
    }
}

// 0x005f56d0 (PDB: 0x005f8530)
void DeleteAllPlanLogs()
{
    for (int i = 0; i < kMaxPlanLogs; ++i) {
        if (s_logs[i] != nullptr) {
            delete s_logs[i];
            s_logs[i] = nullptr;
        }
    }
}

} // namespace cdc
