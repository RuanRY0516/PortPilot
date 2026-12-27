#include "cli.h"
#include "json_report.h"
#include "menu.h"
#include "port_inspector.h"
#include "report.h"
#include "tcp_scanner.h"
#include "udp_scanner.h"
#include "watch.h"

#include <charconv>
#include <optional>
#include <ostream>
#include <string_view>

namespace PortPilot {
namespace {
constexpr auto usage =
    "PortPilot v" PORTPILOT_VERSION " - local IPv4 endpoints\n"
    "  PortPilot                         Interactive menu\n"
    "  PortPilot inspect PORT [--json]   TCP listeners and UDP endpoints on PORT\n"
    "  PortPilot scan [tcp|udp] [--json] List local endpoints\n"
    "  PortPilot watch [PORT] [--interval-ms 200..60000] [--count N] [--json] [--log]\n"
    "    Poll every 1000 ms by default. --log appends to portpilot-events.jsonl.\n"
    "  PortPilot --help                  Show this help\n"
    "  PortPilot --version               Print version\n"
    "Exit codes: 0 completed, 1 query failed, 2 invalid arguments.\n";

int listEndpoints(std::string_view protocol, bool json, std::ostream& output)
{
    const auto processes = getProcessList();
    std::optional<ScanResult> tcp, udp;
    if (protocol != "udp")
        tcp = scanTcpPorts(processes);
    if (protocol != "tcp")
        udp = scanUdpPorts(processes);

    if (json) {
        printJson(output, std::nullopt, tcp ? &*tcp : nullptr, udp ? &*udp : nullptr);
    } else {
        if (tcp) {
            output << "[TCP]\n";
            printScan(output, Protocol::Tcp, *tcp);
        }
        if (udp) {
            output << "[UDP]\n";
            printScan(output, Protocol::Udp, *udp);
        }
    }
    return (tcp && tcp->error) || (udp && udp->error) ? 1 : 0;
}
} // namespace

int runApp(std::span<const char* const> args, std::istream& input,
           std::ostream& output, std::ostream& errors)
{
    using namespace std::string_view_literals;
    if (args.empty())
        return runMenu(input, output);
    const std::string_view command = args.front();
    if (args.size() == 1 && (command == "--help" || command == "-h")) {
        output << usage;
        return 0;
    }
    if (args.size() == 1 && command == "--version") {
        output << PORTPILOT_VERSION "\n";
        return 0;
    }

    if (command == "watch")
        return watchCommand(args.subspan(1), output, errors);

    const bool json = args.back() == "--json"sv;
    if (json)
        args = args.first(args.size() - 1);

    if (command == "inspect" && args.size() == 2) {
        const std::string_view text = args[1];
        Port port{};
        const auto end = text.data() + text.size();
        const auto parsed = std::from_chars(text.data(), end, port);
        if (parsed.ec != std::errc{} || parsed.ptr != end || port == 0) {
            errors << "Invalid port. Use a decimal number from 1 to 65535.\n";
            return 2;
        }
        const auto result = inspectPort(port);
        if (json)
            printJson(output, port, &result.tcp, &result.udp);
        else
            printInspection(output, result);
        return result.tcp.error || result.udp.error ? 1 : 0;
    }
    if (command == "scan") {
        if (args.size() == 1)
            return listEndpoints("both", json, output);
        if (args.size() == 2 && (args[1] == "tcp"sv || args[1] == "udp"sv))
            return listEndpoints(args[1], json, output);
    }
    errors << "Invalid arguments.\n" << usage;
    return 2;
}
} // namespace PortPilot
