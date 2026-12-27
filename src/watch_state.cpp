#include "watch_state.h"

namespace PortPilot {
std::vector<Change> WatchState::update(const ScanResult& scan, std::optional<Port> filter)
{
    std::vector<Change> events;
    if (scan.error) {
        if (lastError != scan.error)
            events.push_back({"ERROR", {}, scan.error});
        lastError = scan.error;
        return events;
    }
    if (lastError) {
        events.push_back({"RECOVERED", {}});
        lastError = 0;
    }

    decltype(previous) current;
    for (const auto& row : scan.rows) {
        if (filter && *filter != row.port)
            continue;
        const Key key{row.port, row.address, row.pid};
        auto& entry = current[key];
        entry = row;
        const auto known = previous.find(key);
        if (entry.process == "Unknown" && known != previous.end())
            entry.process = known->second.process;
    }

    if (!initialized && current.empty())
        events.push_back({"EMPTY", {}});
    for (const auto& [key, row] : previous)
        if (!current.contains(key))
            events.push_back({"RELEASED", row});
    for (const auto& [key, row] : current)
        if (!previous.contains(key))
            events.push_back({initialized ? "OPENED" : "PRESENT", row});

    previous.swap(current);
    initialized = true;
    return events;
}
} // namespace PortPilot
