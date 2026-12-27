#include "udp_scanner.h"
#include "endpoint_table.h"

namespace PortPilot {
ScanResult scanUdpPorts(const ProcessList& processes)
{
    return detail::readEndpointTable<MIB_UDPTABLE_OWNER_PID, MIB_UDPROW_OWNER_PID>(
        processes, [](void* data, DWORD* size) {
            return GetExtendedUdpTable(data, size, FALSE, AF_INET,
                                       UDP_TABLE_OWNER_PID, 0);
        });
}
} // namespace PortPilot
