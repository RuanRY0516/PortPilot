#pragma once

#include "process_utils.h"

namespace PortPilot {
ScanResult scanTcpPorts(const ProcessList& processes);
}
