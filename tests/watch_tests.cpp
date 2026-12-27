#include "watch.h"
#include "watch_state.h"
#include "tcp_scanner.h"
#include "udp_scanner.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace {
int tick = 0;
void require(bool ok, const char* why)
{
    if (!ok)
        throw std::runtime_error(why);
}
}

namespace PortPilot {
ProcessList getProcessList()
{
    ++tick;
    return {};
}
ScanResult scanTcpPorts(const ProcessList&)
{
    if (tick == 2 || tick == 3)
        return {{}, 5};
    if (tick == 5)
        return {};
    return {{{3306, 42, "测试.exe", {}, 0x7f000001},
             {80, 90, "web.exe", {}, 0}}, 0};
}
ScanResult scanUdpPorts(const ProcessList&)
{
    if (tick == 2)
        return {{{3306, 55, "worker.exe", {}, 0}}, 0};
    return {};
}
}

int main()
{
    using namespace PortPilot;
    using namespace std::string_view_literals;
    try {
        WatchState tracker;
        PortInfo a{3306, 10, "one.exe", {}, 0};
        PortInfo b{3306, 20, "two.exe", {}, 0};
        PortInfo c{3306, 20, "two.exe", {}, 0x7f000001};
        auto events = tracker.update({{a, a}, 0}, {});
        require(events.size() == 1 && events[0].event == "PRESENT"sv, "dedup");
        require(tracker.update({{a}, 0}, {}).empty(), "stable");
        events = tracker.update({{c, b}, 0}, {});
        require(events.size() == 3 && events[0].event == "RELEASED"sv &&
                events[0].row->pid == 10 && events[1].event == "OPENED"sv &&
                events[2].row->address == 0x7f000001, "PID switch, multiple addresses");
        b.process = "Unknown";
        require(tracker.update({{b, c}, 0}, {}).empty(), "reorder/name unavailable");
        events = tracker.update({}, {});
        require(events.size() == 2 && events[0].row->process == "two.exe", "remember name");
        require(tracker.update({}, {}).empty(), "no repeated empty events");

        std::ostringstream out, err;
        WatchOptions options;
        options.port = 3306;
        options.count = 5;
        options.intervalMs = 1;
        require(watchPorts(options, out, err) == 1 && tick == 5, "query error exit");
        const auto text = out.str();
        require(text.find("web.exe") == std::string::npos, "port filter");
        require(text.find("127.0.0.1:3306") != std::string::npos, "loopback address");
        require(text.find("ERROR") == text.rfind("ERROR") &&
                text.find("ERROR") < text.find("OPENED  UDP") &&
                text.find("OPENED  UDP") < text.find("RELEASED  UDP") &&
                text.find("RELEASED  UDP") < text.find("RECOVERED") &&
                text.find("RECOVERED") < text.find("RELEASED  TCP") &&
                text.find("RELEASED  TCP") != std::string::npos, "outage and recovery order");
        require(text.find("OPENED  TCP") == std::string::npos, "no false reopen");
        std::cout << "Watcher checks passed.\n";
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
