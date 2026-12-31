// SPDX-License-Identifier: GPL-3.0-or-later
#include "ProcessStats.h"
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif
namespace loimi::tracker {
ProcessStats processStats(){
    ProcessStats out;
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX memory{};
    memory.cb=sizeof(memory);
    DWORD handles=0;
    if(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory),sizeof(memory)))
        out.privateBytes=memory.PrivateUsage;
    if(GetProcessHandleCount(GetCurrentProcess(),&handles))out.handles=handles;
#endif
    return out;
}
}
