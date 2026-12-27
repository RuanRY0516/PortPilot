#pragma once

#include "dashboard.h"
#include "process_utils.h"

namespace PortPilot {
enum class Column { PortNumber, ProtocolName, Address, Pid, Name, Status, Time };
void orderRows(std::vector<Item>& items, Column column, bool descending);
std::string serviceHint(bool tcp, Port port);
std::string addressHint(std::uint32_t address);
std::string parentLabel(ProcessId pid, const ProcessList& names, const ParentList& parents);
}
