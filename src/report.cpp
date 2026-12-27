#include "report.h"
#include <iomanip>
#include <ostream>

namespace PortPilot {
void printScan(std::ostream& out, Protocol protocol, const ScanResult& scan)
{
    const bool tcp = protocol == Protocol::Tcp;
    if (scan.error) {
        out << "[-] " << (tcp ? "TCP" : "UDP") << " query failed: " << scan.error << '\n';
        return;
    }

    out << std::left << std::setw(12) << "PORT" << std::setw(12) << "PID"
        << std::setw(28) << "PROCESS" << (tcp ? "STATUS" : "PROTOCOL")
        << "\n------------------------------------------------------------\n";
    for (const auto& row : scan.rows) {
        out << std::setw(12) << row.port << std::setw(12) << row.pid
            << std::setw(28) << row.process << (tcp ? "LISTENING" : "UDP") << '\n';
    }
    out << (tcp ? "\n[+] Total TCP listening ports: " : "\n[+] Total UDP endpoints: ")
        << scan.rows.size() << '\n';
}

namespace {
void printMatches(std::ostream& out, const ScanResult& matches)
{
    if (matches.error) {
        out << "Query failed: " << matches.error << '\n';
        return;
    }
    if (matches.rows.empty()) {
        out << "Status: NOT FOUND\n";
        return;
    }
    for (const auto& row : matches.rows) {
        out << "Status: OCCUPIED\nPID: " << row.pid
            << "\nProcess: " << row.process << "\nPath: " << row.path << "\n\n";
    }
}
} // namespace

void printInspection(std::ostream& out, const PortInspectionResult& result)
{
    out << "\n========================================\n"
           "           Port Inspection\n"
           "========================================\n"
           "\nTarget Port: " << result.port << "\n\n[TCP]\n";
    printMatches(out, result.tcp);
    out << "[UDP]\n";
    printMatches(out, result.udp);
    out << "\n========================================\n"
           "         Inspection completed\n"
           "========================================\n";
}
} // namespace PortPilot
