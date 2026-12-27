#include "menu.h"
#include "port_inspector.h"
#include "tcp_scanner.h"
#include "udp_scanner.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
int snapshots{};
int paths{};
bool tcpFails{};

void require(bool passed, const char* message)
{
    if (!passed)
        throw std::runtime_error(message);
}

std::string run(const std::string& commands)
{
    std::istringstream input(commands);
    std::ostringstream output;
    require(PortPilot::runMenu(input, output) == 0, "menu exit");
    return output.str();
}
} // namespace

// 测试可执行文件只链接模拟采集函数，不依赖电脑上安装 MySQL。
namespace PortPilot {
ProcessList getProcessList()
{
    ++snapshots;
    return {{42, "example.exe"}, {43, "other.exe"}};
}

std::string getProcessPath(ProcessId pid)
{
    ++paths;
    return pid == 42 ? "C:\\测试\\example.exe" : "Access Denied";
}

ScanResult scanTcpPorts(const ProcessList& names)
{
    if (tcpFails)
        return {{}, 5};
    return {{{1, 11, "Unknown", {}}, {3306, 42, names.at(42), {}},
             {3306, 43, names.at(43), {}}}, 0};
}

ScanResult scanUdpPorts(const ProcessList& names)
{
    return {{{3306, 42, names.at(42), {}}, {65535, 43, names.at(43), {}}}, 0};
}
} // namespace PortPilot

int main()
{
    try {
        const auto result = PortPilot::inspectPort(3306);
        require(snapshots == 1, "one process snapshot per inspection");
        require(result.tcp.rows.size() == 2 && result.udp.rows.size() == 1, "all matches");
        require(paths == 3, "no paths for unrelated ports");
        require(result.tcp.rows[1].path == "Access Denied", "restricted process");

        const auto lists = run("1\n2\n0\n");
        require(lists.find("Total TCP listening ports: 3") != std::string::npos, "TCP list");
        require(lists.find("Total UDP endpoints: 2") != std::string::npos, "UDP list");
        require(paths == 3, "no path requests during listing");

        const auto details = run("3\n3306\n0\n");
        const auto path = "Path: C:\\测试\\example.exe";
        const auto udp = details.find("[UDP]");
        require(udp != std::string::npos && details.find(path) < udp, "TCP path");
        require(details.find(path, udp) != std::string::npos, "UDP path");
        require(details.find("Path: Access Denied") != std::string::npos, "fallback text");

        const auto empty = run("3\n8080\n0\n");
        require(empty.find("[TCP]\nStatus: NOT FOUND\n[UDP]\nStatus: NOT FOUND") !=
                std::string::npos, "missing endpoint");

        for (const auto* invalid : {"0", "-1", "65536", "3306abc", "abc", "999999999999", ""}) {
            const auto text = run(std::string("3\n") + invalid + "\n0\n");
            require(text.find("Invalid port number!") != std::string::npos, "invalid port");
            require(text.find("Goodbye!") != std::string::npos, "menu recovery");
        }
        const auto limits = run("3\n1\n3\n65535\n0\n");
        require(limits.find("Target Port: 1\n") != std::string::npos, "lower limit");
        require(limits.find("Target Port: 65535\n") != std::string::npos, "upper limit");
        require(run("abc\n0\n").find("Invalid input!") != std::string::npos, "bad menu input");
        require(run("3\n").find("Enter port number") != std::string::npos, "EOF at port");
        require(run("").find("Select an option") != std::string::npos, "EOF at menu");

        tcpFails = true;
        const auto failed = run("3\n3306\n0\n");
        require(failed.find("[TCP]\nQuery failed: 5\n[UDP]\nStatus: OCCUPIED") !=
                std::string::npos, "independent protocol failures");
        require(failed.find("NOT FOUND") == std::string::npos, "error must not mean free");
        std::cout << "Core checks passed.\n";
    } catch (const std::exception& error) {
        std::cerr << "Failed: " << error.what() << '\n';
        return 1;
    }
}
