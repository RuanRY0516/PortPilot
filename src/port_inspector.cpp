#include "port_inspector.h"
#include "tcp_scanner.h"
#include "udp_scanner.h"

namespace PortPilot {
namespace {
ScanResult matchingRows(ScanResult scan, Port target)
{
    std::erase_if(scan.rows, [target](const PortInfo& row) {
        return row.port != target;
    });
    for (auto& row : scan.rows)
        row.path = getProcessPath(row.pid);
    return scan;
}
} // namespace

PortInspectionResult inspectPort(Port target)
{
    // 两个协议共享一次进程快照，只查询命中记录的路径。
    const auto processes = getProcessList();
    return {target, matchingRows(scanTcpPorts(processes), target),
                    matchingRows(scanUdpPorts(processes), target)};
}
} // namespace PortPilot
