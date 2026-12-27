#include "menu.h"
#include "port_inspector.h"
#include "report.h"
#include "tcp_scanner.h"
#include "udp_scanner.h"
#include "watch.h"

#include <istream>
#include <ostream>
#include <sstream>
#include <string>

namespace PortPilot {
namespace {
// 每次消费一整行，拒绝 3306abc 之类的输入，也不会污染下一次菜单选择。
bool parseNumber(const std::string& line, int& number)
{
    std::istringstream stream(line);
    if (!(stream >> number))
        return false;
    stream >> std::ws;
    return stream.eof();
}

void showScan(std::ostream& out, Protocol protocol)
{
    const bool tcp = protocol == Protocol::Tcp;
    if (tcp)
        out << "\n[+] Loading process list...\n";
    const auto processes = getProcessList();
    if (tcp) {
        out << "[+] Processes found: " << processes.size()
            << "\n\n[+] Scanning TCP listening ports...\n\n";
        printScan(out, protocol, scanTcpPorts(processes));
    } else {
        out << "\n[+] Scanning UDP ports...\n\n";
        printScan(out, protocol, scanUdpPorts(processes));
    }
}
} // namespace

int runMenu(std::istream& input, std::ostream& output)
{
    std::string line;
    while (true) {
        output << "\n========================================\n"
                  "          PortPilot v" PORTPILOT_VERSION "\n"
                  "========================================\n"
                  "\n1. Scan TCP ports\n2. Scan UDP ports\n"
                  "3. Inspect a port\n4. Watch ports\n0. Exit\n\nSelect an option: " << std::flush;
        if (!std::getline(input, line))
            return 0;

        int choice{};
        if (!parseNumber(line, choice)) {
            output << "Invalid input!\n";
            continue;
        }
        switch (choice) {
        case 1:
            showScan(output, Protocol::Tcp);
            break;
        case 2:
            showScan(output, Protocol::Udp);
            break;
        case 3: {
            output << "Enter port number: " << std::flush;
            if (!std::getline(input, line))
                return 0;
            int port{};
            if (!parseNumber(line, port) || port < 1 || port > 65535) {
                output << "Invalid port number!\n";
                break;
            }
            printInspection(output, inspectPort(static_cast<Port>(port)));
            break;
        }
        case 4: {
            output << "Port (Enter for all, Ctrl+C exits program): " << std::flush;
            if (!std::getline(input, line))
                return 0;
            WatchOptions options;
            if (!line.empty()) {
                int port{};
                if (!parseNumber(line, port) || port < 1 || port > 65535) {
                    output << "Invalid port number!\n";
                    break;
                }
                options.port = static_cast<Port>(port);
            }
            return watchPorts(options, output, output);
        }
        case 0:
            output << "\nGoodbye!\n";
            return 0;
        default:
            output << "Invalid option!\n";
        }
    }
}
} // namespace PortPilot
