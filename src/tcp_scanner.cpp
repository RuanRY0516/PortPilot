#include "tcp_scanner.h"
#include "endpoint_table.h"

namespace PortPilot {
ScanResult scanTcpPorts(const ProcessList& processes)
{
    return detail::readEndpointTable<MIB_TCPTABLE_OWNER_PID, MIB_TCPROW_OWNER_PID>(
        processes, [](void* data, DWORD* size) {
            return GetExtendedTcpTable(data, size, FALSE, AF_INET,
                                       TCP_TABLE_OWNER_PID_LISTENER, 0);
        });
}
} // namespace PortPilot
