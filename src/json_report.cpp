#include "json_report.h"

#include <ostream>
#include <string_view>

namespace PortPilot {
void writeJsonString(std::ostream& out, std::string_view value)
{
    static constexpr char hex[] = "0123456789abcdef";
    out.put('"');
    for (unsigned char c : value) {
        if (c == '"' || c == '\\') {
            out.put('\\').put(static_cast<char>(c));
        } else if (c < 0x20) {
            out << "\\u00" << hex[c >> 4] << hex[c & 15];
        } else {
            out.put(static_cast<char>(c));
        }
    }
    out.put('"');
}

namespace {
void writeProtocol(std::ostream& out, const ScanResult& result)
{
    out << "{\"error\":";
    if (result.error)
        out << result.error;
    else
        out << "null";

    out << ",\"rows\":[";
    bool first = true;
    for (const auto& row : result.rows) {
        if (!first)
            out << ',';
        first = false;
        out << "{\"port\":" << row.port << ",\"pid\":" << row.pid << ",\"process\":";
        writeJsonString(out, row.process);
        if (!row.path.empty()) {
            if (row.path == "Access Denied" || row.path == "Path unavailable") {
                out << ",\"path\":null,\"pathError\":";
                writeJsonString(out, row.path);
            } else {
                out << ",\"path\":";
                writeJsonString(out, row.path);
            }
        }
        out << '}';
    }
    out << "]}";
}
} // namespace

void printJson(std::ostream& out, std::optional<Port> port,
               const ScanResult* tcp, const ScanResult* udp)
{
    out << "{\"version\":\"" PORTPILOT_VERSION "\",\"family\":\"IPv4\"";
    if (port)
        out << ",\"port\":" << *port;
    if (tcp) {
        out << ",\"tcp\":";
        writeProtocol(out, *tcp);
    }
    if (udp) {
        out << ",\"udp\":";
        writeProtocol(out, *udp);
    }
    out << "}\n";
}
} // namespace PortPilot
