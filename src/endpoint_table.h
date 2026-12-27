#pragma once

// 此私有头文件只供 Windows 扫描模块使用。
#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>

#include "process_utils.h"
#include <algorithm>
#include <cstddef>
#include <cstring>

namespace PortPilot::detail {
// TCP 和 UDP 共用缓冲区分配、错误处理、进程匹配和排序。
// Windows 返回变长表。按 SDK 声明的偏移复制每行，避免依赖缓冲区对齐。
template<class Table, class Row, class Query>
ScanResult readEndpointTable(const ProcessList& processes, Query query)
{
    std::vector<unsigned char> buffer;
    DWORD size = 0;
    for (int attempt = 0; attempt < 5; ++attempt) {
        const DWORD status = query(buffer.empty() ? nullptr : buffer.data(), &size);
        if (status == ERROR_INSUFFICIENT_BUFFER) {
            // 两次查询之间可能刚好有新进程绑定了端口。
            if (size <= buffer.size())
                return {{}, status};
            buffer.resize(size);
            continue;
        }
        if (status == ERROR_NO_DATA)
            return {};
        if (status != NO_ERROR)
            return {{}, status};
        if (buffer.empty())
            return {};

        constexpr auto offset = offsetof(Table, table);
        if (buffer.size() < offset)
            return {{}, ERROR_INVALID_DATA};
        DWORD count{};
        std::memcpy(&count, buffer.data() + offsetof(Table, dwNumEntries), sizeof(count));
        if (count > (buffer.size() - offset) / sizeof(Row))
            return {{}, ERROR_INVALID_DATA};

        ScanResult result;
        result.rows.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            Row row{};
            std::memcpy(&row, buffer.data() + offset + i * sizeof(Row), sizeof(Row));
            const Port port = ntohs(static_cast<u_short>(row.dwLocalPort));
            const auto it = processes.find(row.dwOwningPid);
            result.rows.push_back({port, row.dwOwningPid,
                                   it == processes.end() ? "Unknown" : it->second, {},
                                   ntohl(row.dwLocalAddr)});
        }
        std::stable_sort(result.rows.begin(), result.rows.end(),
                         [](const PortInfo& a, const PortInfo& b) {
                             return a.port < b.port;
                         });
        return result;
    }
    return {{}, ERROR_INSUFFICIENT_BUFFER};
}
} // namespace PortPilot::detail
