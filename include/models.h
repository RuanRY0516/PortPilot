#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace PortPilot {
using Port = std::uint16_t;
using ProcessId = std::uint32_t;

struct PortInfo {
    Port port{};
    ProcessId pid{};
    std::string process;
    std::string path;
    std::uint32_t address{}; // IPv4，主机字节序
};

// 空列表和查询失败必须分开表示，避免误报 NOT FOUND。
struct ScanResult {
    std::vector<PortInfo> rows;
    std::uint32_t error{};
};

struct PortInspectionResult {
    Port port{};
    ScanResult tcp;
    ScanResult udp;
};
} // namespace PortPilot
