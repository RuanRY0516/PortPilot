#pragma once

#include "watch_state.h"
#include <deque>
#include <string_view>

namespace PortPilot {
struct Item {
    bool tcp{};
    PortInfo row;
    std::string event, time;
    std::uint32_t error{};
    std::uint64_t id{};
    bool same(const Item& other) const;
};

std::string formatAddress(std::uint32_t address);
class Dashboard {
    struct Channel {
        WatchState state;
        std::vector<PortInfo> rows;
        std::uint32_t error{};
    };
    Channel tcp, udp;
    std::deque<Item> history;
    std::uint64_t serial{}, transitions{};
    void consume(Channel&, bool, ScanResult, const std::string&);
public:
    std::size_t processCount() const;
    std::string bindings(ProcessId pid) const;
    std::uint64_t changes() const { return transitions; }
    void update(ScanResult, ScanResult, const std::string& time);
    // protocol 0 = all, 1 = TCP, 2 = UDP.
    std::vector<Item> visible(bool changes, int protocol, std::string query) const;
    std::size_t count(bool isTcp) const { return (isTcp ? tcp : udp).rows.size(); }
    std::uint32_t error(bool isTcp) const { return (isTcp ? tcp : udp).error; }
};
}
