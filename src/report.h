#pragma once

#include "models.h"
#include <iosfwd>

namespace PortPilot {
enum class Protocol { Tcp, Udp };

void printScan(std::ostream& out, Protocol protocol, const ScanResult& scan);
void printInspection(std::ostream& out, const PortInspectionResult& result);
}
