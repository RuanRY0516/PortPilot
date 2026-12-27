#include "cli.h"
#include "tcp_scanner.h"
#include "udp_scanner.h"

#include <initializer_list>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
int snapshots = 0;
bool failTcp = false;

void require(bool condition, const char* description)
{
    if (!condition)
        throw std::runtime_error(description);
}

std::string invoke(std::initializer_list<const char*> args, int expected = 0)
{
    std::istringstream in("0\n");
    std::ostringstream out, err;
    const int code = PortPilot::runApp({args.begin(), args.size()}, in, out, err);
    require(code == expected, "unexpected exit code");
    if (expected == 2)
        require(out.str().empty() && !err.str().empty(), "invalid command output");
    else
        require(err.str().empty(), "unexpected stderr");
    return out.str();
}
} // namespace

namespace PortPilot {
ProcessList getProcessList()
{
    ++snapshots;
    return {{24, "mysql.exe"}, {30, "a\"b\t.exe"}};
}
std::string getProcessPath(ProcessId pid)
{
    return pid == 24 ? "D:\\测试\\mysql.exe" : "Access Denied";
}
ScanResult scanTcpPorts(const ProcessList& processes)
{
    if (failTcp)
        return {{}, 5};
    return {{{3306, 24, processes.at(24), {}}}, 0};
}
ScanResult scanUdpPorts(const ProcessList& processes)
{
    return {{{3306, 30, processes.at(30), {}}}, 0};
}
} // namespace PortPilot

int main()
{
    try {
        require(invoke({}).find("Goodbye!") != std::string::npos, "menu");
        require(invoke({"--help"}).find("inspect PORT") != std::string::npos, "help");
        require(invoke({"--version"}) == PORTPILOT_VERSION "\n", "version");
        for (const auto* invalid : {"", "-1", "0", "65536", "1.5", "3306x", " 1", "1 "})
            invoke({"inspect", invalid}, 2);
        invoke({"inspect"}, 2);
        invoke({"--json"}, 2);
        invoke({"scan", "abc"}, 2);
        invoke({"scan", "--json", "--json"}, 2);
        invoke({"inspect", "123", "--bad"}, 2);
        invoke({"watch", "0"}, 2);
        invoke({"watch", "65536"}, 2);
        invoke({"watch", "--interval-ms", "199"}, 2);
        invoke({"watch", "--count", "0"}, 2);
        invoke({"watch", "3306", "3307"}, 2);
        invoke({"watch", "--log", "--log"}, 2);
        invoke({"watch", "--count"}, 2);
        require(snapshots == 0, "invalid arguments and help should never query Windows");

        const auto json = invoke({"inspect", "3306", "--json"});
        require(json.starts_with("{") && json.ends_with("}\n"), "single JSON document");
        require(json.find(R"("path":"D:\\测试\\mysql.exe")") != std::string::npos, "UTF-8 path");
        require(json.find(R"("process":"a\"b\u0009.exe")") != std::string::npos, "escaping");
        require(json.find(R"("path":null,"pathError":"Access Denied")") != std::string::npos,
                "access denied");
        require(snapshots == 1, "shared snapshot");
        require(invoke({"inspect", "1"}).find("NOT FOUND") != std::string::npos, "no match");
        require(invoke({"inspect", "65535", "--json"}).find("\"rows\":[]") !=
                std::string::npos, "empty array");
        require(invoke({"scan"}).find("[UDP]") != std::string::npos, "combined scan");
        require(invoke({"scan", "tcp", "--json"}).find("\"udp\"") == std::string::npos,
                "TCP only");

        const auto stream = invoke({"watch", "3306", "--count", "1", "--json"});
        require(stream.starts_with("{") && stream.find("PRESENT") != std::string::npos &&
                stream.find("mysql.exe") != std::string::npos, "watch json");
        failTcp = true;
        require(invoke({"scan", "udp"}).find("[TCP]") == std::string::npos, "UDP only");
        invoke({"scan"}, 1);
        const auto failed = invoke({"inspect", "3306", "--json"}, 1);
        require(failed.find(R"("tcp":{"error":5,"rows":[]})") != std::string::npos,
                "Windows error");
        require(failed.find(R"("pid":30)") != std::string::npos, "partial success");
        std::cout << "CLI checks passed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
