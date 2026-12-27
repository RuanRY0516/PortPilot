#pragma once

#include "models.h"
#include <map>

namespace PortPilot {
using ProcessList = std::map<ProcessId, std::string>;

using ParentList = std::map<ProcessId, ProcessId>;
ProcessList getProcessList();
ProcessList getProcessList(ParentList& parents);
std::string getProcessPath(ProcessId pid);
} // namespace PortPilot
