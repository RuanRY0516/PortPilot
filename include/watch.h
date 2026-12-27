#pragma once

#include "models.h"
#include <iosfwd>
#include <optional>
#include <span>

namespace PortPilot {
struct WatchOptions {
    std::optional<Port> port;
    unsigned intervalMs = 1000;
    unsigned count = 0; // 0 仅供内部表示持续观察
    bool json = false;
    bool log = false;
};

int watchPorts(const WatchOptions& options, std::ostream& output, std::ostream& errors);
int watchCommand(std::span<const char* const> args, std::ostream& output, std::ostream& errors);
}
