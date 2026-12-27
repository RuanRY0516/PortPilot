#pragma once

#include "models.h"
#include <map>
#include <optional>
#include <tuple>

namespace PortPilot {
struct Change {
    const char* event;
    std::optional<PortInfo> row;
    std::uint32_t error{};
};

// 每个协议各保留一份最近成功的快照。相同地址、端口、PID 的重复记录合并。
class WatchState {
    using Key = std::tuple<Port, std::uint32_t, ProcessId>;
    std::map<Key, PortInfo> previous;
    bool initialized = false;
    std::uint32_t lastError{};
public:
    std::vector<Change> update(const ScanResult& scan, std::optional<Port> filter);
};
}
