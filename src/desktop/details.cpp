#include "details.h"
#include <algorithm>
#include <set>

namespace PortPilot {
void orderRows(std::vector<Item>& items, Column column, bool descending)
{
    auto less = [column](const Item& a, const Item& b) {
        switch (column) {
        case Column::PortNumber: return a.row.port < b.row.port;
        case Column::ProtocolName: return a.tcp > b.tcp;
        case Column::Address: return a.row.address < b.row.address;
        case Column::Pid: return a.row.pid < b.row.pid;
        case Column::Name: return a.row.process < b.row.process;
        case Column::Status: return a.event == b.event ? a.tcp > b.tcp : a.event < b.event;
        case Column::Time: return a.id < b.id; // 事件序号在跨午夜时仍然有序
        }
        return false;
    };
    std::stable_sort(items.begin(), items.end(), [&](const Item& a, const Item& b) {
        return descending ? less(b,a) : less(a,b);
    });
}

std::string serviceHint(bool tcp, Port port)
{
    if (port == 53) return "DNS";
    if (!tcp) {
        switch (port) {
        case 123: return "NTP";
        case 5353: return "mDNS";
        case 1434: return "SQL Server Browser";
        case 443: return "QUIC / HTTP/3";
        default: return {};
        }
    }
    switch (port) {
    case 22: return "SSH";
    case 80: return "HTTP";
    case 443: return "HTTPS";
    case 445: return "SMB";
    case 1433: return "SQL Server";
    case 3306: return "MySQL";
    case 33060: return "MySQL X";
    case 5432: return "PostgreSQL";
    case 6379: return "Redis";
    case 8080: return "HTTP (备用)";
    default: return {};
    }
}

std::string addressHint(std::uint32_t address)
{
    if (!address) return "全部本机 IPv4 地址";
    if ((address >> 24) == 127) return "仅本机回环";
    return "指定 IPv4 地址";
}

std::string parentLabel(ProcessId pid, const ProcessList& names, const ParentList& parents)
{
    const auto entry = parents.find(pid);
    if (entry == parents.end() || !entry->second) return "无可用记录";
    const auto name = names.find(entry->second);
    return (name == names.end() ? std::string("名称不可用") : name->second)
         + "  (" + std::to_string(entry->second) + ")";
}

std::size_t Dashboard::processCount() const
{
    std::set<ProcessId> pids;
    for (auto channel : {&tcp,&udp})
        for (const auto& row : channel->rows)
            if (row.pid) pids.insert(row.pid);
    return pids.size();
}

std::string Dashboard::bindings(ProcessId pid) const
{
    if (!pid) return {};
    std::string result;
    for (auto channel : {&tcp,&udp}) {
        std::set<Port> ports;
        for (const auto& row : channel->rows)
            if (row.pid == pid) ports.insert(row.port);
        if (ports.empty()) continue;
        if (!result.empty()) result += "   ";
        result += channel == &tcp ? "TCP " : "UDP ";
        for (auto p : ports) {
            if (p != *ports.begin()) result += ", ";
            result += std::to_string(p);
        }
    }
    return result;
}
}
