#include "watch.h"
#include "watch_state.h"
#include "json_report.h"
#include "tcp_scanner.h"
#include "udp_scanner.h"

#include <charconv>
#include <chrono>
#include <ctime>
#include <fstream>
#include <ostream>
#include <string_view>
#include <thread>

namespace PortPilot {
namespace {
std::string timestamp(std::chrono::system_clock::time_point now, bool local)
{
    using namespace std::chrono;
    const auto secs = floor<seconds>(now);
    const auto raw = system_clock::to_time_t(secs);
#ifdef _MSC_VER
    std::tm storage{};
    const auto* utc = (local ? localtime_s(&storage, &raw) : gmtime_s(&storage, &raw)) == 0 ? &storage : nullptr;
#else
    const auto* utc = local ? std::localtime(&raw) : std::gmtime(&raw);
#endif
    char buffer[32]{};
    if (!utc || !std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", utc))
        return "unknown";
    const auto ms = duration_cast<milliseconds>(now - secs).count();
    return std::string(buffer) + "." + std::to_string(1000 + ms).substr(1) + (local ? "" : "Z");
}

std::string ipv4(std::uint32_t address)
{
    return std::to_string(address >> 24) + "." + std::to_string((address >> 16) & 255)
         + "." + std::to_string((address >> 8) & 255) + "." + std::to_string(address & 255);
}

void emit(std::ostream& out, const std::string& time, const char* protocol,
          const Change& change, std::optional<Port> filter, bool json)
{
    if (json) {
        out << "{\"time\":\"" << time << "\",\"event\":\"" << change.event
            << "\",\"protocol\":\"" << protocol << '"';
        if (change.row) {
            const auto& row = *change.row;
            out << ",\"address\":\"" << ipv4(row.address) << "\",\"port\":" << row.port
                << ",\"pid\":" << row.pid << ",\"process\":";
            writeJsonString(out, row.process);
        } else if (filter) {
            out << ",\"port\":" << *filter;
        }
        if (change.error)
            out << ",\"error\":" << change.error;
        out << "}\n";
    } else {
        out << time << "  " << change.event << "  " << protocol;
        if (change.row) {
            const auto& row = *change.row;
            out << "  " << ipv4(row.address) << ':' << row.port << "  PID " << row.pid
                << "  " << row.process;
        } else if (filter) {
            out << "  port " << *filter;
        }
        if (change.error)
            out << "  Windows error " << change.error;
        out << '\n';
    }
}

bool positive(std::string_view arg, unsigned& value)
{
    const auto end = arg.data() + arg.size();
    const auto result = std::from_chars(arg.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end && value > 0;
}
} // namespace

int watchPorts(const WatchOptions& options, std::ostream& output, std::ostream& errors)
{
    std::ofstream log;
    if (options.log) {
        log.open("portpilot-events.jsonl", std::ios::app | std::ios::binary);
        if (!log) {
            errors << "Cannot append to portpilot-events.jsonl in the current directory.\n";
            return 1;
        }
    }
    if (!options.json) {
        output << "Watching local IPv4 TCP/UDP (local time), interval " << options.intervalMs
               << " ms. Ctrl+C exits.\n";
        if (options.log)
            output << "Appending events to portpilot-events.jsonl\n";
        output.flush();
    }
    WatchState tcpState, udpState;
    bool failed = false;
    unsigned left = options.count;
    while (true) {
        const auto start = std::chrono::steady_clock::now();
        const auto names = getProcessList();
        const auto tcp = scanTcpPorts(names);
        const auto udp = scanUdpPorts(names);
        const auto now = std::chrono::system_clock::now();
        const auto time = timestamp(now, !options.json);
        const auto logTime = options.log ? timestamp(now, false) : std::string{};
        if (tcp.error || udp.error)
            failed = true;
        const auto publish = [&](const char* protocol, const auto& changes) {
            for (const auto& change : changes) {
                emit(output, time, protocol, change, options.port, options.json);
                if (options.log)
                    emit(log, logTime, protocol, change, options.port, true);
            }
        };
        publish("TCP", tcpState.update(tcp, options.port));
        publish("UDP", udpState.update(udp, options.port));
        if (!output.flush() || (options.log && !log.flush())) {
            errors << "Could not write watch output or event log.\n";
            return 1;
        }
        if (left && --left == 0)
            return failed ? 1 : 0;
        std::this_thread::sleep_until(start + std::chrono::milliseconds(options.intervalMs));
    }
}

int watchCommand(std::span<const char* const> args, std::ostream& output, std::ostream& errors)
{
    WatchOptions options;
    bool hasInterval = false;
    const auto invalid = [&]() {
        errors << "Usage: PortPilot watch [PORT] [--interval-ms 200..60000] "
                  "[--count N] [--json] [--log]\n";
        return 2;
    };
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string_view arg = args[i];
        unsigned value{};
        if (arg == "--json" && !options.json) {
            options.json = true;
        } else if (arg == "--log" && !options.log) {
            options.log = true;
        } else if (arg == "--interval-ms" && !hasInterval && i + 1 < args.size()) {
            if (!positive(args[++i], value) || value < 200 || value > 60000)
                return invalid();
            options.intervalMs = value;
            hasInterval = true;
        } else if (arg == "--count" && !options.count && i + 1 < args.size()) {
            if (!positive(args[++i], options.count))
                return invalid();
        } else if (!options.port && positive(arg, value) && value <= 65535) {
            options.port = static_cast<Port>(value);
        } else {
            return invalid();
        }
    }
    return watchPorts(options, output, errors);
}
} // namespace PortPilot
