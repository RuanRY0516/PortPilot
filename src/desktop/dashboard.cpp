#include "dashboard.h"
#include <algorithm>
#include <utility>

namespace PortPilot {
bool Item::same(const Item& other) const
{
    if (id || other.id)
        return id == other.id;
    return tcp == other.tcp && row.pid == other.row.pid && row.port == other.row.port
           && row.address == other.row.address && row.process == other.row.process;
}

std::string formatAddress(std::uint32_t ip)
{
    return std::to_string(ip >> 24) + "." + std::to_string((ip >> 16) & 255)
        + "." + std::to_string((ip >> 8) & 255) + "." + std::to_string(ip & 255);
}

void Dashboard::consume(Channel& data, bool isTcp, ScanResult scan, const std::string& time)
{
    for (const auto& change : data.state.update(scan, {})) {
        const std::string event = change.event;
        if (event == "PRESENT" || event == "EMPTY")
            continue;
        if(event=="OPENED" || event=="RELEASED") ++transitions;
        history.push_front({isTcp, change.row.value_or(PortInfo{}), event,
                            time, change.error, ++serial});
        if (history.size() > 1000)
            history.pop_back();
    }
    data.error = scan.error;
    if (!scan.error)
        data.rows = std::move(scan.rows);
}

void Dashboard::update(ScanResult t, ScanResult u, const std::string& time)
{
    consume(tcp, true, std::move(t), time);
    consume(udp, false, std::move(u), time);
}

static std::string lower(std::string s)
{
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c + ('a' - 'A'));
    return s;
}

std::vector<Item> Dashboard::visible(bool changes, int protocol, std::string query) const
{
    std::vector<Item> result;
    query = lower(std::move(query));
    auto add = [&](const Item& item) {
        if (protocol && protocol != (item.tcp ? 1 : 2))
            return;
        const auto& r = item.row;
        if (query.starts_with("pid:")) {
            if (!r.port || query.substr(4) != std::to_string(r.pid)) return;
        } else if (query.starts_with("port:")) {
            if (!r.port || query.substr(5) != std::to_string(r.port)) return;
        } else if (!query.empty() && lower(r.process).find(query) == std::string::npos &&
            (!r.port || (formatAddress(r.address).find(query) == std::string::npos &&
            std::to_string(r.pid) != query && std::to_string(r.port) != query)))
            return;
        result.push_back(item);
    };
    if (changes) {
        for (const auto& entry : history)
            add(entry);
    } else {
        for (const auto& row : tcp.rows)
            add({true, row, {}, {}});
        for (const auto& row : udp.rows)
            add({false, row, {}, {}});
        std::stable_sort(result.begin(), result.end(), [](const Item& a, const Item& b) {
            return a.row.port < b.row.port;
        });
    }
    return result;
}
}
